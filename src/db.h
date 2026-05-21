#ifndef DB_H
#define DB_H

#include <cstdint>
#include <string>
#include <vector>

// --- Data Definitions ---
const uint32_t COLUMN_USERNAME_SIZE = 32;
const uint32_t COLUMN_EMAIL_SIZE = 255;

struct Row {
    uint32_t id;
    char username[COLUMN_USERNAME_SIZE + 1];
    char email[COLUMN_EMAIL_SIZE + 1];
};

// --- Serialization Constants ---
const uint32_t ID_SIZE = sizeof(uint32_t);
const uint32_t USERNAME_SIZE = COLUMN_USERNAME_SIZE + 1;
const uint32_t EMAIL_SIZE = COLUMN_EMAIL_SIZE + 1;
const uint32_t ID_OFFSET = 0;
const uint32_t USERNAME_OFFSET = ID_OFFSET + ID_SIZE;
const uint32_t EMAIL_OFFSET = USERNAME_OFFSET + USERNAME_SIZE;
const uint32_t ROW_SIZE = ID_SIZE + USERNAME_SIZE + EMAIL_SIZE;

// --- Paging & B-Tree Constants ---
const uint32_t PAGE_SIZE = 4096;
const uint32_t TABLE_MAX_PAGES = 100;
const uint32_t ROWS_PER_PAGE = PAGE_SIZE / ROW_SIZE;
const uint32_t TABLE_MAX_ROWS = ROWS_PER_PAGE * TABLE_MAX_PAGES;

// --- Components ---

class Pager {
public:
    int file_descriptor;
    uint32_t file_length;
    uint32_t num_pages;
    void* pages[TABLE_MAX_PAGES];

    Pager(const std::string& filename);
    ~Pager();
    void* get_page(uint32_t page_num);
    void flush(uint32_t page_num);
};

class Table {
public:
    uint32_t num_rows;
    Pager* pager;

    Table(const std::string& filename);
    ~Table();
};

class Cursor {
public:
    Table* table;
    uint32_t row_num;
    bool end_of_table;

    Cursor(Table* table, bool is_end);
    void* value();
    void advance();
};

// --- Execution & Parsing ---
enum class ExecuteResult { SUCCESS, TABLE_FULL };
enum class MetaCommandResult { SUCCESS, UNRECOGNIZED_COMMAND };
enum class PrepareResult { SUCCESS, SYNTAX_ERROR, UNRECOGNIZED_STATEMENT };
enum class StatementType { INSERT, SELECT };

struct Statement {
    StatementType type;
    Row row_to_insert; 
};

// Utility functions
void serialize_row(Row* source, void* destination);
void deserialize_row(void* source, Row* destination);
void print_row(Row* row);

#endif