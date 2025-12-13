#include "data/lobster.h"
#include "utilities/time.h"

#include <iostream>
#include <cmath>

using namespace std;
using namespace data::lobster;

// ==================== MarketDepth Implementation ====================

MarketDepth::MarketDepth():
    data::MarketDepth(),
    msg_csv_(),
    ob_csv_(),
    current_date_(0)
{}

MarketDepth::MarketDepth(string msg_file_path, string ob_file_path, int date):
    MarketDepth()
{
    LoadCSV(msg_file_path, ob_file_path, date);
}

void MarketDepth::LoadCSV(string msg_path, string ob_path, int date)
{
    Reset();

    current_date_ = date;
    msg_csv_.openFile(msg_path);
    ob_csv_.openFile(ob_path);

    LoadNext();
}

bool MarketDepth::_LoadRow()
{
    // Load message row (should have 7 columns)
    while (msg_row_.size() != 7) {
        if (not msg_csv_.hasData())
            return false;
        msg_csv_.next(msg_row_);
    }

    // Load corresponding orderbook row (should have 40 columns)
    while (ob_row_.size() != 40) {
        if (not ob_csv_.hasData())
            return false;
        ob_csv_.next(ob_row_);
    }

    return (msg_row_.size() == 7 && ob_row_.size() == 40);
}

bool MarketDepth::_ParseRow()
{
    try {
        // Parse timestamp from message file (in seconds since midnight)
        double time_seconds = stod(msg_row_.at(MSG_TIME));
        long time_millis = (long)(time_seconds * 1000.0);

        record_next.date = current_date_;
        record_next.time = time_millis;

        // Parse orderbook data
        // Columns are interleaved: Ask price, Ask volume, Bid price, Bid volume (repeated 10 times)
        // Each level i has: ask_price at 4*i, ask_volume at 4*i+1, bid_price at 4*i+2, bid_volume at 4*i+3
        for (int i = 0; i < 10; i++) {
            int ask_price_col = i * 4;
            int ask_volume_col = i * 4 + 1;
            int bid_price_col = i * 4 + 2;
            int bid_volume_col = i * 4 + 3;

            if (ask_price_col >= 40 || ask_volume_col >= 40 || bid_price_col >= 40 || bid_volume_col >= 40)
                break;

            // Parse ask side
            try {
                double ask_price_cents = stod(ob_row_.at(ask_price_col));
                long ask_volume = stol(ob_row_.at(ask_volume_col));

                // Convert from cents to dollars
                double ask_price = ask_price_cents / 10000.0;

                if (ask_price > 0.0 && ask_volume > 0) {
                    record_next.ask_prices[i] = ask_price;
                    record_next.ask_volumes[i] = ask_volume;
                } else {
                    record_next.ask_prices[i] = 0.0;
                    record_next.ask_volumes[i] = 0;
                }
            } catch (const exception& e) {
                record_next.ask_prices[i] = 0.0;
                record_next.ask_volumes[i] = 0;
            }

            // Parse bid side
            try {
                double bid_price_cents = stod(ob_row_.at(bid_price_col));
                long bid_volume = stol(ob_row_.at(bid_volume_col));

                // Convert from cents to dollars
                double bid_price = bid_price_cents / 10000.0;

                if (bid_price > 0.0 && bid_volume > 0) {
                    record_next.bid_prices[i] = bid_price;
                    record_next.bid_volumes[i] = bid_volume;
                } else {
                    record_next.bid_prices[i] = 0.0;
                    record_next.bid_volumes[i] = 0;
                }
            } catch (const exception& e) {
                record_next.bid_prices[i] = 0.0;
                record_next.bid_volumes[i] = 0;
            }
        }

        msg_row_.clear();
        ob_row_.clear();

        return true;
    } catch (const exception& e) {
        cerr << "Error parsing LOBSTER row: " << e.what() << endl;
        msg_row_.clear();
        ob_row_.clear();
        return false;
    }
}

bool MarketDepth::_LoadNext()
{
    if (not msg_csv_.isOpen() or not ob_csv_.isOpen())
        return false;

    while (true) {
        if (not _LoadRow())
            break;

        if (_ParseRow())
            return true;
    }

    return false;
}

long MarketDepth::_TimeLookAhead()
{
    if (not _LoadRow())
        return -1;

    try {
        double time_seconds = stod(msg_row_.at(MSG_TIME));
        return (long)(time_seconds * 1000.0);
    } catch (const exception& e) {
        return -1;
    }
}

void MarketDepth::Reset()
{
    Streamer::Reset();

    msg_csv_.closeFile();
    ob_csv_.closeFile();
    msg_row_.clear();
    ob_row_.clear();
}

void MarketDepth::SkipN(long n)
{
    for (long i = 0; i < n; i++) {
        msg_csv_.skip(1);
        ob_csv_.skip(1);
    }
}

// ==================== TimeAndSales Implementation ====================

TimeAndSales::TimeAndSales():
    data::TimeAndSales(),
    csv_(),
    current_date_(0)
{}

TimeAndSales::TimeAndSales(string file_path, int date):
    TimeAndSales()
{
    LoadCSV(file_path, date);
}

void TimeAndSales::LoadCSV(string path, int date)
{
    Reset();

    current_date_ = date;
    csv_.openFile(path);
    LoadNext();
}

bool TimeAndSales::_LoadRow()
{
    while (row_.size() != 7) {
        if (not csv_.hasData())
            return false;

        csv_.next(row_);
    }

    if (row_.size() == 7)
        return true;
    else
        return false;
}

bool TimeAndSales::_ParseRow()
{
    try {
        // Parse timestamp
        double time_seconds = stod(row_.at(MSG_TIME));
        long time_millis = (long)(time_seconds * 1000.0);

        record_next.date = current_date_;
        record_next.time = time_millis;

        // Only process execution events (type 4 = execution visible, 5 = execution hidden)
        int msg_type = stoi(row_.at(MSG_TYPE));
        if (msg_type == 4 || msg_type == 5) {
            double price_cents = stod(row_.at(PRICE));
            long size = stol(row_.at(SIZE));

            // Convert from cents to dollars
            double price = price_cents / 10000.0;

            if (price > 0.0 && size > 0) {
                record_next.transactions[price] += size;
            }
        }

        row_.clear();

        return true;
    } catch (const exception& e) {
        cerr << "Error parsing LOBSTER TimeAndSales row: " << e.what() << endl;
        row_.clear();
        return false;
    }
}

bool TimeAndSales::_LoadNext()
{
    if (not csv_.isOpen() or not _LoadRow())
        return false;

    // Parse the row_
    long la = 0;
    long target = _TimeLookAhead();
    do {
        if (la == -1 or (not _ParseRow()))
            return false;

        la = _TimeLookAhead();

    } while (la <= target);

    return true;
}

long TimeAndSales::_TimeLookAhead()
{
    if (not _LoadRow())
        return -1;

    try {
        double time_seconds = stod(row_.at(MSG_TIME));
        return (long)(time_seconds * 1000.0);
    } catch (const exception& e) {
        return -1;
    }
}

void TimeAndSales::Reset()
{
    Streamer::Reset();

    csv_.closeFile();
    row_.clear();
}

void TimeAndSales::SkipN(long n)
{
    csv_.skip(n);
}
