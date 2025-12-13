#ifndef DATA_LOBSTER_H
#define DATA_LOBSTER_H

#include "data/streamer.h"
#include "utilities/csv.h"

#include <map>
#include <string>
#include <vector>
#include <utility>
#include <fstream>

namespace data {
namespace lobster {

class MarketDepth: public data::MarketDepth
{
    // Message columns
    enum MessageColumns
    {
        MSG_TIME = 0,
        MSG_TYPE = 1,
        ORDER_ID = 2,
        SIZE = 3,
        PRICE = 4,
        SIDE = 5,
        EXTRA = 6
    };

    // Orderbook columns: 40 columns with interleaved bid/ask prices and volumes
    // Columns alternate: Ask price, Ask volume, Bid price, Bid volume (repeated 10 times)
    // Columns 0-3: Best ask (0,1), best bid (2,3)
    // Columns 4-7: 2nd best ask (4,5), 2nd best bid (6,7)
    // ... and so on up to columns 36-39: 10th best ask (36,37), 10th best bid (38,39)

    private:
        CSV msg_csv_;
        CSV ob_csv_;
        vector<string> msg_row_;
        vector<string> ob_row_;

        int current_date_;

        bool _LoadRow();
        bool _ParseRow();

        bool _LoadNext();

        long _TimeLookAhead();

    public:
        MarketDepth();
        MarketDepth(string msg_file_path, string ob_file_path, int date);

        void LoadCSV(string msg_path, string ob_path, int date);

        void Reset();
        void SkipN(long n = 1L);
};

class TimeAndSales: public data::TimeAndSales
{
    enum MessageColumns
    {
        MSG_TIME = 0,
        MSG_TYPE = 1,
        ORDER_ID = 2,
        SIZE = 3,
        PRICE = 4,
        SIDE = 5,
        EXTRA = 6
    };

    private:
        CSV csv_;
        vector<string> row_;
        int current_date_;

        bool _LoadRow();
        bool _ParseRow();

        bool _LoadNext();

        long _TimeLookAhead();

    public:
        TimeAndSales();
        TimeAndSales(string file_path, int date);

        void LoadCSV(string path, int date);

        void Reset();
        void SkipN(long n = 1L);
};

}
}

#endif
