# LOBSTER Data Parser - Architecture & Design

## Architecture Overview

```
┌─────────────────────────────────────────────────────┐
│         Intraday<T1, T2> Environment                │
│     (Templates for MarketDepth & TimeAndSales)      │
└──────────────────┬──────────────────────────────────┘
                   │
         ┌─────────┴─────────┐
         │                   │
         ▼                   ▼
    ┌────────────┐      ┌──────────────┐
    │ MarketDepth│      │TimeAndSales  │
    │ <T1 = >    │      │ <T2 = >      │
    └────────────┘      └──────────────┘
         │                   │
    ┌────┴─────────────┬─────┴────────┐
    │                  │              │
    ▼                  ▼              ▼
┌─────────────┐ ┌────────────┐ ┌──────────────┐
│basic::      │ │lobster::   │ │other         │
│MarketDepth  │ │MarketDepth │ │implementations
└─────────────┘ └────────────┘ └──────────────┘
    │              │
    │              │
    └──────┬───────┘
           │
           ▼
    ┌──────────────────┐
    │Streamer<Record>  │
    │ (Base Template)  │
    └──────────────────┘
```

## Data Flow

### MarketDepth (Order Book Snapshots)

```
LOBSTER Files
    │
    ├─→ message_file.csv ──┐
    │   (time, event_type  │
    │    order_id, size,   │
    │    price, side)      │
    │                      │
    └─→ orderbook_file.csv─┤
        (bid1_p, bid1_v,   │
         bid2_p, bid2_v,   │
         ...,ask1_p, ask1_v)
         │
         ▼
    ┌─────────────────────────────┐
    │MarketDepth::LoadNext()      │
    │  1. Read both CSV rows      │
    │  2. Parse timestamp         │
    │  3. Extract top 5 levels    │
    │  4. Convert prices/times    │
    │  5. Populate record         │
    └─────────────────────────────┘
         │
         ▼
    ┌─────────────────────────────┐
    │MarketDepthRecord            │
    │  - date (YYYYMMDD)          │
    │  - time (milliseconds)      │
    │  - bid_prices[5]            │
    │  - bid_volumes[5]           │
    │  - ask_prices[5]            │
    │  - ask_volumes[5]           │
    └─────────────────────────────┘
```

### TimeAndSales (Execution Events)

```
LOBSTER Message File
    │
    ├─→ message_file.csv
    │   (time, event_type,
    │    order_id, size,
    │    price, side)
    │
    ▼
┌─────────────────────────────┐
│TimeAndSales::LoadNext()     │
│  1. Read CSV row            │
│  2. Parse timestamp         │
│  3. Filter by event type    │
│     (4=visible, 5=hidden)   │
│  4. Convert price/time      │
│  5. Populate transactions   │
└─────────────────────────────┘
     │
     ▼
┌─────────────────────────────┐
│TimeAndSalesRecord           │
│  - date (YYYYMMDD)          │
│  - time (milliseconds)      │
│  - transactions:            │
│    map<price, volume>       │
└─────────────────────────────┘
```

## File Organization

```
rl_markets/
├── include/data/
│   ├── basic.h           (Existing: CSV-based parser)
│   ├── lobster.h         (NEW: LOBSTER-specific parser)
│   ├── streamer.h        (Base template classes)
│   ├── records.h         (Data structures)
│   └── reuters.h         (Other format)
│
├── src/data/
│   ├── basic.cpp         (Existing implementation)
│   ├── lobster.cpp       (NEW: LOBSTER implementation)
│   ├── streamer.cpp      (Base template implementation)
│   └── records.cpp       (Data structure methods)
│
├── test/
│   ├── test_LOBSTER.cpp  (NEW: LOBSTER tests)
│   ├── test_Book.cpp     (Existing tests)
│   ├── test_Market.cpp   (Existing tests)
│   └── ...
│
└── config/
    ├── example.yaml      (Existing config)
    └── lobster_example.yaml (NEW: LOBSTER example)
```

## Class Hierarchy

```
Streamer<R>  (Template Base)
    │
    ├─ Streamer<MarketDepthRecord>
    │   ├─ data::MarketDepth (Abstract)
    │   │   ├─ basic::MarketDepth
    │   │   └─ lobster::MarketDepth  (NEW)
    │   │
    │   └─ Streamer<TimeAndSalesRecord>
    │       ├─ data::TimeAndSales (Abstract)
    │       │   ├─ basic::TimeAndSales
    │       │   └─ lobster::TimeAndSales (NEW)
```

## Template Usage

The LOBSTER parser integrates with the template-based system:

```cpp
// Generic usage (compile-time polymorphism)
template<class T1, class T2>
class Intraday : public Base {
    T1 market_depth;      // Can be basic::MarketDepth or lobster::MarketDepth
    T2 time_and_sales;    // Can be basic::TimeAndSales or lobster::TimeAndSales
};

// Usage
Intraday<basic::MarketDepth, basic::TimeAndSales> env1;
Intraday<lobster::MarketDepth, lobster::TimeAndSales> env2;  // NEW
```

## Conversion Pipeline

### Time Conversion
```
Input (LOBSTER)         Processing          Output (Internal)
─────────────────────────────────────────────────────────────
34200.000098855  →  × 1000.0  →  34200000   milliseconds
34200.001234567  →  × 1000.0  →  34200001   milliseconds
```

### Price Conversion
```
Input (LOBSTER)         Processing          Output (Internal)
─────────────────────────────────────────────────────────────
2099000 cents    →  ÷ 10000.0  →  209.90    dollars
2098900 cents    →  ÷ 10000.0  →  209.89    dollars
```

## Memory Model

The parser uses a rotating buffer system for streaming:

```
Streamer<R>:
  ┌────────────┐
  │ record_1   │  ←─┐
  ├────────────┤    │
  │ record_2   │    ├─ Rotates after each LoadNext()
  ├────────────┤    │
  │ record_3   │  ←─┘
  └────────────┘
      │ │ │
      │ │ └─→ record_next (being populated)
      │ └───→ record_curr (current result)
      └─────→ record_last (previous)
```

Only 3 records in memory at a time - efficient for large files!

## Error Handling Strategy

```
CSV Input
   │
   ▼
┌──────────────────┐
│ _LoadRow()       │  - Load CSV row
│ Validation:      │  - Check column count
│ - Size == 7?    │  - Return false if invalid
│ - Size == 40?    │
└──────┬───────────┘
       │ (valid)
       ▼
┌──────────────────┐
│ _ParseRow()      │  - Parse string to number
│ Try/Catch:       │  - Validate ranges
│ - stod()         │  - Return false on error
│ - stol()         │  - Clear row_ on error
│ - stoi()         │
└──────┬───────────┘
       │ (success)
       ▼
┌──────────────────┐
│ record_next      │  - Set date/time
│ ready            │  - Set prices/volumes
└──────────────────┘
```

## Integration Points

### With Intraday Environment
1. `Intraday::LoadData()` calls `MarketDepth::LoadCSV()` and `TimeAndSales::LoadCSV()`
2. `Intraday::UpdateBookProfiles()` calls `LoadNext()` on both streamers
3. Records are accessed via `Record()` and used for market state updates

### With Market Engine
1. MarketDepthRecord → Order book state
2. TimeAndSalesRecord → Trade execution models
3. Times synchronized for accurate simulation

## Design Decisions

### Why Parallel File Reading?
- LOBSTER provides two synchronized files
- MarketDepth needs both message and orderbook info
- Reading in sync ensures data consistency

### Why Execution Event Filter?
- TimeAndSales should only include actual trades
- Event types 4 and 5 are actual executions
- Other types (cancellation, deletion) don't affect trade history

### Why Convert to Milliseconds?
- Existing system uses milliseconds internally
- Decimal seconds in LOBSTER add precision overhead
- Integer milliseconds sufficient for trading simulation

### Why Template-Based?
- Allows runtime selection of data source
- Zero virtual function overhead
- Compile-time polymorphism is faster
- Easy to add new parsers without modifying core code

## Performance Characteristics

| Operation | Complexity | Notes |
|-----------|-----------|-------|
| LoadNext() | O(1) | Single row read/parse |
| SkipN(n) | O(n) | Linear in skipped rows |
| Record() | O(1) | Direct reference |
| Memory | O(1) | Fixed 3-record buffer |
| File I/O | Sequential | Streaming, minimal seeks |

## Future Extensibility

To add support for new market data formats:

1. Create `include/data/newformat.h`
2. Create `src/data/newformat.cpp`
3. Inherit from `data::MarketDepth` and `data::TimeAndSales`
4. Implement `_LoadNext()` and `_TimeLookAhead()`
5. Use with `Intraday<newformat::MarketDepth, newformat::TimeAndSales>`

No changes needed to core framework!
