#include "miniredis/command_factory.h"

#include "manual_clock.h"
#include <gtest/gtest.h>

using namespace miniredis;

TEST(CommandFactoryTest, ParsesSetGetDel) {
    CommandFactory f;
    Store s;
    EXPECT_EQ(f.create("SET a 1")->execute(s), "OK");
    EXPECT_EQ(f.create("GET a")->execute(s), "1");
    EXPECT_EQ(f.create("DEL a")->execute(s), "1");
}

TEST(CommandFactoryTest, CommandNamesAreCaseInsensitive) {
    CommandFactory f;
    Store s;
    f.create("set a 1")->execute(s);
    EXPECT_EQ(f.create("gEt a")->execute(s), "1");
}

TEST(CommandFactoryTest, ExtraWhitespaceIsIgnored) {
    CommandFactory f;
    Store s;
    EXPECT_EQ(f.create("  SET   a    1  ")->execute(s), "OK");
}

TEST(CommandFactoryTest, SetJoinsTheRemainingWordsIntoTheValue) {
    CommandFactory f;
    Store s;
    f.create("SET greeting hello   big world")->execute(s);
    EXPECT_EQ(f.create("GET greeting")->execute(s), "hello big world");
}

TEST(CommandFactoryTest, SetNeedsAKeyAndAValue) {
    CommandFactory f;
    EXPECT_THROW(f.create("SET"), ParseError);
    EXPECT_THROW(f.create("SET a"), ParseError);
}

TEST(CommandFactoryTest, TtlReportsMissingPersistentAndExpiringKeys) {
    CommandFactory f;
    ManualClock clock;
    Store s(clock);
    EXPECT_EQ(f.create("TTL k")->execute(s), "-2");
    f.create("SET k v")->execute(s);
    EXPECT_EQ(f.create("TTL k")->execute(s), "-1");
    f.create("EXPIRE k 10")->execute(s);
    clock.advance(std::chrono::milliseconds(2500));
    EXPECT_EQ(f.create("TTL k")->execute(s), "8");
    EXPECT_THROW(f.create("TTL"), ParseError);
}

TEST(CommandFactoryTest, RejectsEmptyLine) {
    CommandFactory f;
    EXPECT_THROW(f.create(""), ParseError);
    EXPECT_THROW(f.create("   "), ParseError);
}

TEST(CommandFactoryTest, RejectsUnknownCommand) {
    CommandFactory f;
    EXPECT_THROW(f.create("FLY a"), ParseError);
}

TEST(CommandFactoryTest, RejectsWrongArgumentCount) {
    CommandFactory f;
    EXPECT_THROW(f.create("SET a"), ParseError);
    EXPECT_THROW(f.create("GET"), ParseError);
    EXPECT_THROW(f.create("DEL a b"), ParseError);
}

TEST(CommandFactoryTest, CustomCommandCanBeRegistered) {
    struct Ping : Command {
        std::string execute(Store&) const override { return "PONG"; }
    };
    CommandFactory f;
    f.registerCommand("PING", [](const CommandFactory::Args&) { return std::make_unique<Ping>(); });
    Store s;
    EXPECT_EQ(f.create("ping")->execute(s), "PONG");
}

TEST(CommandFactoryTest, ParsesExpire) {
    CommandFactory f;
    Store s;
    s.set("a", "1");
    EXPECT_EQ(f.create("EXPIRE a 30")->execute(s), "1");
}

TEST(CommandFactoryTest, RejectsInvalidExpireArguments) {
    CommandFactory f;
    EXPECT_THROW(f.create("EXPIRE a"), ParseError);
    EXPECT_THROW(f.create("EXPIRE a soon"), ParseError);
    EXPECT_THROW(f.create("EXPIRE a 10s"), ParseError);
    EXPECT_THROW(f.create("EXPIRE a 0"), ParseError);
    EXPECT_THROW(f.create("EXPIRE a -5"), ParseError);
}

TEST(CommandFactoryTest, DecoratorReceivesTheWordsAndCanReplaceTheCommand) {
    struct Wrapped : Command {
        explicit Wrapped(std::string inner) : inner_(std::move(inner)) {}
        std::string execute(Store&) const override { return "wrapped " + inner_; }
        std::string inner_;
    };
    CommandFactory f;
    std::vector<std::string> seen;
    f.setDecorator([&seen](const CommandFactory::Args& words, std::unique_ptr<Command> command) {
        seen = words;
        Store scratch;
        return std::make_unique<Wrapped>(command->execute(scratch));
    });
    Store s;
    EXPECT_EQ(f.create("set  a 1")->execute(s), "wrapped OK");
    EXPECT_EQ(seen, (std::vector<std::string>{"set", "a", "1"}));
}

TEST(CommandFactoryTest, DecoratorIsNotCalledForInvalidCommands) {
    CommandFactory f;
    int calls = 0;
    f.setDecorator([&calls](const CommandFactory::Args&, std::unique_ptr<Command> command) {
        ++calls;
        return command;
    });
    EXPECT_THROW(f.create("SET a"), ParseError);
    EXPECT_THROW(f.create("NOPE"), ParseError);
    EXPECT_EQ(calls, 0);
}

TEST(CommandFactoryTest, RejectsExpireTimesThatWouldOverflow) {
    CommandFactory f;
    EXPECT_THROW(f.create("EXPIRE k 10000000000"), ParseError);
    EXPECT_THROW(f.create("EXPIRE k 9223372036854775807"), ParseError);
    Store s;
    f.create("SET k v")->execute(s);
    f.create("EXPIRE k 3153600000")->execute(s);
    EXPECT_EQ(f.create("TTL k")->execute(s), "3153600000");
}
