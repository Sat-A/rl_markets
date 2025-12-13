# LOBSTER Data Parser Integration

## Overview

The RL Markets codebase now includes a data parser for LOBSTER (Limit Order Book System - The Efficient Reconstructor) market data format. This parser enables the simulation framework to work directly with real order book and message data from LOBSTER.

## LOBSTER Data Format

LOBSTER provides two CSV files for each trading day:

1. **Message file** (`*_message_*.csv`): Contains order book events
   - Time (seconds since midnight, as decimal)
   - Event type (1=submission, 2=cancellation, 3=deletion, 4=execution visible, 5=execution hidden, 6=trading halt, 7=auction)
   - Order ID
   - Size
   - Price (in cents)
   - Side (1=buy/bid, -1=sell/ask)
   - Additional info

2. **Order book file** (`*_orderbook_*.csv`): Contains L10 snapshots after each event
   - 10 bid price/volume pairs (columns 0-19)
   - 10 ask price/volume pairs (columns 20-39)

## Usage

### Header Files

Include the LOBSTER data parser in your code:

```cpp
#include "data/lobster.h"

using namespace data::lobster;
```

### MarketDepth Parser

The `MarketDepth` class reads order book snapshots:

```cpp
// Constructor
lobster::MarketDepth market_depth(message_file_path, orderbook_file_path, date);

// Load data
market_depth.LoadCSV(msg_path, ob_path, date);

// Iterate through records
while (market_depth.LoadNext()) {
    const data::MarketDepthRecord& rec = market_depth.Record();
    
    // Access data
    int date = rec.date;           // YYYYMMDD format
    long time = rec.time;          // milliseconds since midnight
    
    // Top 5 bid/ask prices and volumes
    for (int i = 0; i < 5; i++) {
        double bid_price = rec.bid_prices[i];
        long bid_vol = rec.bid_volumes[i];
        double ask_price = rec.ask_prices[i];
        long ask_vol = rec.ask_volumes[i];
    }
}
```

### TimeAndSales Parser

The `TimeAndSales` class processes execution events:

```cpp
// Constructor
lobster::TimeAndSales time_sales(message_file_path, date);

// Load data
time_sales.LoadCSV(msg_path, date);

// Iterate through records
while (time_sales.LoadNext()) {
    const data::TimeAndSalesRecord& rec = time_sales.Record();
    
    // Access data
    int date = rec.date;           // YYYYMMDD format
    long time = rec.time;          // milliseconds since midnight
    
    // Transactions map: price -> volume
    for (const auto& tx : rec.transactions) {
        double price = tx.first;
        long volume = tx.second;
    }
}
```

### Integration with Intraday Environment

The LOBSTER parser integrates seamlessly with the existing `Intraday` environment:

```cpp
#include "environment/intraday.h"
#include "data/lobster.h"

using namespace environment;
using namespace data::lobster;

// Create environment with LOBSTER data
Intraday<lobster::MarketDepth, lobster::TimeAndSales> env(config);

// Load data
string ticker = "AMZN.NASDAQ";
string msg_path = "/path/to/AMZN_2024-12-02_..._message_10.csv";
string ob_path = "/path/to/AMZN_2024-12-02_..._orderbook_10.csv";

env.LoadData(ticker, msg_path, ob_path);
env.Initialise();
```

## Data Conversion

The LOBSTER parser automatically handles data format conversions:

- **Time**: Converts from seconds (decimal) to milliseconds (integer) since midnight
- **Price**: Converts from cents to dollars (divides by 10000)
- **Execution events**: Only processes execution events (type 4 and 5)

## Example Data

Sample LOBSTER data for AMZN on 2024-12-02 is available at:
```
/home/myuser/data/rawLOBSTER/AMZN/2024_Dec/
```

The data is in the standard LOBSTER format with:
- L10 depth (10 levels of order book)
- Timestamp resolution to microseconds
- Complete tick-by-tick data

## Testing

The LOBSTER parser includes comprehensive tests:

```bash
cd /home/myuser/rl_markets/build
./do_tests "[LOBSTER]"
```

Tests verify:
- Correct parsing of message and order book files
- Proper date and time handling
- Accurate price/volume extraction
- Multiple record loading

## Implementation Details

### Files Added

1. `include/data/lobster.h` - Header file with MarketDepth and TimeAndSales classes
2. `src/data/lobster.cpp` - Implementation of LOBSTER parser
3. `test/test_LOBSTER.cpp` - Unit tests

### Key Classes

- **data::lobster::MarketDepth**: Extends `data::MarketDepth` to parse LOBSTER order book data
- **data::lobster::TimeAndSales**: Extends `data::TimeAndSales` to parse LOBSTER execution events

### Features

- Supports parallel reading of message and order book files
- Handles missing/invalid data gracefully
- Converts LOBSTER format to internal representation
- Fully compatible with existing Intraday environment

## Limitations

- Prices are converted to dollars (may have precision issues for very small prices)
- Only L10 depth is supported (first 10 price levels)
- Execution events are detected by type (4 or 5) - adjust if needed

## References

For more information about LOBSTER data format, visit: https://lobsterdata.com/
