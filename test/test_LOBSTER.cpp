#include <catch2/catch_all.hpp>
#include "data/lobster.h"

using namespace std;
using namespace data;

SCENARIO("LOBSTER MarketDepth", "[LOBSTER]") {

    GIVEN("LOBSTER market depth data for AMZN 2024-12-02") {
        string msg_path = "/home/myuser/data/rawLOBSTER/AMZN/2024_Dec/AMZN_2024-12-02_34200000_57600000_message_10.csv";
        string ob_path = "/home/myuser/data/rawLOBSTER/AMZN/2024_Dec/AMZN_2024-12-02_34200000_57600000_orderbook_10.csv";

        lobster::MarketDepth md(msg_path, ob_path, 20241202);

        THEN("should load first record via LoadNext") {
            bool loaded = md.LoadNext();
            REQUIRE(loaded);

            const MarketDepthRecord& rec = md.Record();

            REQUIRE(rec.date == 20241202);
            REQUIRE(rec.time >= 0);
            REQUIRE(rec.bid_prices[0] > 0.0);
            REQUIRE(rec.ask_prices[0] > 0.0);
        }

        THEN("should be able to load multiple records") {
            for (int i = 0; i < 10; i++) {
                bool loaded = md.LoadNext();
                REQUIRE(loaded);

                const MarketDepthRecord& rec = md.Record();
                REQUIRE(rec.date == 20241202);
                REQUIRE(rec.time >= 0);
            }
        }
    }
}

SCENARIO("LOBSTER TimeAndSales", "[LOBSTER]") {

    GIVEN("LOBSTER message data for AMZN 2024-12-02") {
        string msg_path = "/home/myuser/data/rawLOBSTER/AMZN/2024_Dec/AMZN_2024-12-02_34200000_57600000_message_10.csv";

        lobster::TimeAndSales tas(msg_path, 20241202);

        THEN("should load first record via LoadNext") {
            bool loaded = tas.LoadNext();
            REQUIRE(loaded);

            const TimeAndSalesRecord& rec = tas.Record();
            REQUIRE(rec.date == 20241202);
            REQUIRE(rec.time >= 0);
        }

        THEN("should be able to load multiple records") {
            for (int i = 0; i < 10; i++) {
                bool loaded = tas.LoadNext();
                REQUIRE(loaded);

                const TimeAndSalesRecord& rec = tas.Record();
                REQUIRE(rec.date == 20241202);
                REQUIRE(rec.time >= 0);
            }
        }
    }
}
