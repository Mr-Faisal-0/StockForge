#include "stockforge/config.hpp"
#include "stockforge/crypto.hpp"
#include "stockforge/database.hpp"
#include "stockforge/formatter.hpp"
#include "stockforge/repositories.hpp"

#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include <vector>

using namespace stockforge;

TEST(CryptoTest, Sha256KnownVectors) {
    // NIST FIPS 180-4 test vectors
    EXPECT_EQ(sha256Hex(""),
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    EXPECT_EQ(sha256Hex("abc"),
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    EXPECT_EQ(sha256Hex("admin123"),
              "240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9");
    EXPECT_EQ(sha256Hex("cashier123"),
              "b4c94003c562bb0d89535eca77f07284fe560fd48a7cc1ed99f0a56263d616ba");
}

TEST(CryptoTest, PasswordVerification) {
    std::string hash = sha256Hex("s3cr3t!");
    EXPECT_TRUE(verifyPasswordHash("s3cr3t!", hash));
    EXPECT_FALSE(verifyPasswordHash("wrong", hash));
    EXPECT_FALSE(verifyPasswordHash("s3cr3t!", "short"));
}

TEST(ConfigTest, CliArgsOverrideDefaults) {
    const char* argv[] = {
        "stockforge",
        "--host", "127.0.0.1",
        "--port", "33061",
        "--user", "shop_user",
        "--password", "pass123",
        "--db", "shop_db",
        "--no-ssl",
        "--no-color",
        "report"
    };
    CliArgs args = parseCliArgs(static_cast<int>(sizeof(argv) / sizeof(argv[0])),
                                const_cast<char**>(argv));
    EXPECT_EQ(args.db_config.host, "127.0.0.1");
    EXPECT_EQ(args.db_config.port, 33061u);
    EXPECT_EQ(args.db_config.user, "shop_user");
    EXPECT_EQ(args.db_config.password, "pass123");
    EXPECT_EQ(args.db_config.database, "shop_db");
    EXPECT_FALSE(args.db_config.use_ssl);
    EXPECT_TRUE(args.no_color);
    ASSERT_EQ(args.positional.size(), 1u);
    EXPECT_EQ(args.positional[0], "report");
}

TEST(ConfigTest, RejectsInvalidPort) {
    const char* argv[] = {"stockforge", "--port", "99999"};
    EXPECT_THROW(parseCliArgs(static_cast<int>(sizeof(argv) / sizeof(argv[0])),
                              const_cast<char**>(argv)),
                 std::invalid_argument);
}

TEST(SqlSplitterTest, HandlesCommentsAndQuotedSemicolons) {
    std::string script =
        "-- header comment\n"
        "CREATE TABLE test (id INT, note VARCHAR(50));\n"
        "/* multi-line\n"
        "   comment; inside */\n"
        "INSERT INTO test VALUES (1, 'hello; world');\n"
        "SELECT * FROM test;\n";

    auto stmts = splitSqlStatements(script);
    ASSERT_EQ(stmts.size(), 3u);
    EXPECT_EQ(stmts[0], "CREATE TABLE test (id INT, note VARCHAR(50))");
    EXPECT_EQ(stmts[1], "INSERT INTO test VALUES (1, 'hello; world')");
    EXPECT_EQ(stmts[2], "SELECT * FROM test");
}

TEST(SqlIdentifierTest, ValidatesSafeNames) {
    EXPECT_TRUE(isValidSqlIdentifier("stockforge"));
    EXPECT_TRUE(isValidSqlIdentifier("stockforge_test_01"));
    EXPECT_FALSE(isValidSqlIdentifier(""));
    EXPECT_FALSE(isValidSqlIdentifier("bad-name"));
    EXPECT_FALSE(isValidSqlIdentifier("db; DROP TABLE users;"));
}

TEST(FormatterTest, RendersAlignedTableAndCurrency) {
    EXPECT_EQ(formatCurrency(14.5), "$14.50");
    EXPECT_EQ(truncateText("Short", 10), "Short");
    EXPECT_EQ(truncateText("Very Long Product Name", 10), "Very Lo...");

    TableFormatter tbl({"ID", "Name", "Price"}, {true, false, true});
    tbl.addRow({"1", "Tea", "$18.00"});
    std::ostringstream oss;
    tbl.render(oss);
    std::string out = oss.str();
    EXPECT_NE(out.find("| ID | Name | Price  |"), std::string::npos);
    EXPECT_NE(out.find("|  1 | Tea  | $18.00 |"), std::string::npos);
}

TEST(ReorderAnalyticsTest, ComputesVelocityLeadTimeTarget) {
    // Low stock with fast sales velocity (2/day, 3-day lead -> 17 days target = 34 units)
    int qty = ReportService::computeRecommendedOrderQty(5, 10, 2.0, 3);
    EXPECT_EQ(qty, 29);

    // Zero velocity falls back to 2x reorder level target (20 - 8 = 12)
    int fallback_qty = ReportService::computeRecommendedOrderQty(8, 10, 0.0, 2);
    EXPECT_EQ(fallback_qty, 12);

    // Already well stocked
    EXPECT_EQ(ReportService::computeRecommendedOrderQty(60, 10, 0.5, 2), 0);
}
