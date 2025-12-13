# Quick Start: Using LOBSTER Data with RL Markets

## 5-Minute Setup

### 1. Build the Project
```bash
cd /home/myuser/rl_markets
./configure
cd build
make
```

### 2. Run Tests (Verify Installation)
```bash
./do_tests "[LOBSTER]"
```

Expected output:
```
All tests passed (68 assertions in 2 test cases)
```

### 3. Use in Your Code

#### Option A: With Existing Intraday Environment
```cpp
#include "environment/intraday.h"
#include "data/lobster.h"

int main() {
    Config config = load_config("config/example.yaml");
    
    // Create environment with LOBSTER data
    Intraday<data::lobster::MarketDepth, 
             data::lobster::TimeAndSales> env(config);
    
    // Load LOBSTER files
    env.LoadData("AMZN.NASDAQ",
        "/home/myuser/data/rawLOBSTER/AMZN/2024_Dec/AMZN_2024-12-02_34200000_57600000_message_10.csv",
        "/home/myuser/data/rawLOBSTER/AMZN/2024_Dec/AMZN_2024-12-02_34200000_57600000_orderbook_10.csv");
    
    // Initialize
    if (!env.Initialise()) {
        return 1;
    }
    
    // Use environment...
    return 0;
}
```

#### Option B: Direct Usage
```cpp
#include "data/lobster.h"

int main() {
    // Market Depth
    data::lobster::MarketDepth md(
        "/path/to/message_file.csv",
        "/path/to/orderbook_file.csv",
        20241202);
    
    while (md.LoadNext()) {
        const auto& rec = md.Record();
        // Process market depth: rec.bid_prices, rec.ask_volumes, etc.
    }
    
    // Time and Sales
    data::lobster::TimeAndSales tas(
        "/path/to/message_file.csv",
        20241202);
    
    while (tas.LoadNext()) {
        const auto& rec = tas.Record();
        // Process trades: rec.transactions (price -> volume map)
    }
    
    return 0;
}
```

## Key Classes

### data::lobster::MarketDepth
- **Constructor**: `MarketDepth(msg_path, ob_path, date)`
- **Methods**: `LoadNext()`, `Record()`, `SkipN(n)`
- **Data**: `record.bid_prices[5]`, `record.ask_prices[5]`, `record.bid_volumes[5]`, `record.ask_volumes[5]`

### data::lobster::TimeAndSales  
- **Constructor**: `TimeAndSales(msg_path, date)`
- **Methods**: `LoadNext()`, `Record()`, `SkipN(n)`
- **Data**: `record.transactions` (map<double, long>)

## Available Test Data

Location: `/home/myuser/data/rawLOBSTER/AMZN/2024_Dec/`

Files:
- `AMZN_2024-12-02_34200000_57600000_message_10.csv` (1.2M lines)
- `AMZN_2024-12-02_34200000_57600000_orderbook_10.csv` (1.2M lines)
- Plus 10 more trading days (Dec 2-13, 2024)

## Data Format Details

**Message File Columns:**
0. Time (seconds since midnight, decimal)
1. Event type (1-7)
2. Order ID
3. Size
4. Price (in cents)
5. Side (1=buy, -1=sell)
6. Extra info

**Orderbook File Format:**
- 40 columns total
- Columns 0-19: Bid side (L10)
- Columns 20-39: Ask side (L10)
- Parser extracts top 5 levels

## Time Format

LOBSTER uses seconds since midnight as decimal:
- Input: `34200.123456` seconds
- Converted to: `34200123` milliseconds (integer)
- Used internally: `long time_millis`

## Price Format

LOBSTER uses integer cents:
- Input: `2099000` cents
- Converted to: `209.90` dollars (double)
- Formula: `price_dollars = cents / 10000.0`

## Troubleshooting

### Build Issues
```bash
# Clean rebuild
rm -rf build
./configure
cd build
make
```

### Tests Not Found
```bash
# Verify test compilation
./do_tests --list-tests | grep LOBSTER
```

### File Not Found
```bash
# Check file paths are absolute
ls -la "/home/myuser/data/rawLOBSTER/AMZN/2024_Dec/"
```

## Next Steps

1. **Run Tests**: `./do_tests "[LOBSTER]"`
2. **Read Documentation**: See `LOBSTER_PARSER.md`
3. **Check Implementation**: See `include/data/lobster.h` and `src/data/lobster.cpp`
4. **Integrate**: Use `data::lobster::MarketDepth` and `data::lobster::TimeAndSales` in your code
5. **Extend**: Modify for your specific needs

## Documentation

- **Full Documentation**: `LOBSTER_PARSER.md`
- **Implementation Details**: `IMPLEMENTATION_SUMMARY.md`
- **Example Config**: `config/lobster_example.yaml`
- **Example Tests**: `test/test_LOBSTER.cpp`

## Support

For issues or questions:
1. Check `LOBSTER_PARSER.md` for detailed documentation
2. Review `test/test_LOBSTER.cpp` for usage examples
3. Look at existing `include/data/basic.h` for similar patterns
