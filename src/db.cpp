#include "db.h"
#include <iostream>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

// --- Serialization ---
void serialize_row(Row* source, void* destination) {
    char* dest = static_cast<char*>(destination);
    memcpy(dest + ID_OFFSET, &(source->id), ID_SIZE);
    memcpy(dest + USERNAME_OFFSET, &(source->username), USERNAME_SIZE);
    memcpy(dest + EMAIL_OFFSET, &(source->email), EMAIL_SIZE);
}

void deserialize_row(void* source, Row* destination) {
    char* src = static_cast<char*>(source);
    memcpy(&(destination->id), src + ID_OFFSET, ID_SIZE);
    memcpy(&(destination->username), src + USERNAME_OFFSET, USERNAME_SIZE);
    memcpy(&(destination->email), src + EMAIL_OFFSET, EMAIL_SIZE);
}

void print_row(Row* row) {
    std::cout << "(" << row->id << ", " << row->username << ", " << row->email << ")\n";
}

// --- Pager (Disk I/O & Caching) ---
Pager::Pager(const std::string& filename) {
    // Open file with read/write permissions, create if doesn't exist
    file_descriptor = open(filename.c_str(), O_RDWR | O_CREAT, S_IWUSR | S_IRUSR);
    if (file_descriptor == -1) {
        std::cerr << "Unable to open file.\n";
        exit(EXIT_FAILURE);
    }

    file_length = lseek(file_descriptor, 0, SEEK_END);
    num_pages = (file_length / PAGE_SIZE);

    if (file_length % PAGE_SIZE != 0) {
        std::cerr << "Db file is not a whole number of pages. Corrupt file.\n";
        exit(EXIT_FAILURE);
    }

    for (uint32_t i = 0; i < TABLE_MAX_PAGES; i++) {
        pages[i] = nullptr;
    }
}

Pager::~Pager() {
    close(file_descriptor);
}

void* Pager::get_page(uint32_t page_num) {
    if (page_num > TABLE_MAX_PAGES) {
        std::cerr << "Tried to fetch page number out of bounds.\n";
        exit(EXIT_FAILURE);
    }

    // Cache miss. Allocate memory and load from disk.
    if (pages[page_num] == nullptr) {
        void* page = malloc(PAGE_SIZE);
        uint32_t num_pages_in_file = file_length / PAGE_SIZE;

        if (file_length % PAGE_SIZE) {
            num_pages_in_file += 1;
        }

        if (page_num <= num_pages_in_file) {
            lseek(file_descriptor, page_num * PAGE_SIZE, SEEK_SET);
            ssize_t bytes_read = read(file_descriptor, page, PAGE_SIZE);
            if (bytes_read == -1) {
                std::cerr << "Error reading file.\n";
                exit(EXIT_FAILURE);
            }
        }
        pages[page_num] = page;
    }
    return pages[page_num];
}

void Pager::flush(uint32_t page_num) {
    if (pages[page_num] == nullptr) {
        std::cerr << "Tried to flush null page\n";
        exit(EXIT_FAILURE);
    }

    off_t offset = lseek(file_descriptor, page_num * PAGE_SIZE, SEEK_SET);
    if (offset == -1) {
        std::cerr << "Error seeking.\n";
        exit(EXIT_FAILURE);
    }

    ssize_t bytes_written = write(file_descriptor, pages[page_num], PAGE_SIZE);
    if (bytes_written == -1) {
        std::cerr << "Error writing.\n";
        exit(EXIT_FAILURE);
    }
}

// --- Table ---
Table::Table(const std::string& filename) {
    pager = new Pager(filename);
    num_rows = pager->file_length / ROW_SIZE;
}

Table::~Table() {
    uint32_t num_full_pages = num_rows / ROWS_PER_PAGE;

    for (uint32_t i = 0; i < num_full_pages; i++) {
        if (pager->pages[i] != nullptr) {
            pager->flush(i);
            free(pager->pages[i]);
            pager->pages[i] = nullptr;
        }
    }

    // There may be a partial page to write to the end of the file
    uint32_t additional_rows = num_rows % ROWS_PER_PAGE;
    if (additional_rows > 0) {
        uint32_t page_num = num_full_pages;
        if (pager->pages[page_num] != nullptr) {
            pager->flush(page_num);
            free(pager->pages[page_num]);
            pager->pages[page_num] = nullptr;
        }
    }

    delete pager;
}

// --- Cursor (Iteration over Table) ---
Cursor::Cursor(Table* table, bool is_end) : table(table) {
    if (is_end) {
        row_num = table->num_rows;
        end_of_table = true;
    } else {
        row_num = 0;
        end_of_table = (table->num_rows == 0);
    }
}

void* Cursor::value() {
    uint32_t page_num = row_num / ROWS_PER_PAGE;
    void* page = table->pager->get_page(page_num);
    uint32_t row_offset = row_num % ROWS_PER_PAGE;
    uint32_t byte_offset = row_offset * ROW_SIZE;
    return static_cast<char*>(page) + byte_offset;
}

void Cursor::advance() {
    row_num += 1;
    if (row_num >= table->num_rows) {
        end_of_table = true;
    }
}