#include "db.h"
#include <iostream>
#include <string>
#include <sstream>

MetaCommandResult do_meta_command(const std::string& command, Table* table) {
    if (command == ".exit") {
        delete table;
        exit(EXIT_SUCCESS);
    } else {
        return MetaCommandResult::UNRECOGNIZED_COMMAND;
    }
}

PrepareResult prepare_statement(const std::string& input, Statement* statement) {
    if (input.substr(0, 6) == "insert") {
        statement->type = StatementType::INSERT;
        std::istringstream iss(input.substr(7));
        
        if (!(iss >> statement->row_to_insert.id >> statement->row_to_insert.username >> statement->row_to_insert.email)) {
            return PrepareResult::SYNTAX_ERROR;
        }
        return PrepareResult::SUCCESS;
    }
    if (input.substr(0, 6) == "select") {
        statement->type = StatementType::SELECT;
        return PrepareResult::SUCCESS;
    }
    return PrepareResult::UNRECOGNIZED_STATEMENT;
}

ExecuteResult execute_insert(Statement* statement, Table* table) {
    if (table->num_rows >= TABLE_MAX_ROWS) {
        return ExecuteResult::TABLE_FULL;
    }

    Row* row_to_insert = &(statement->row_to_insert);
    Cursor cursor(table, true); // Point to end of table

    serialize_row(row_to_insert, cursor.value());
    table->num_rows += 1;

    return ExecuteResult::SUCCESS;
}

ExecuteResult execute_select(Statement* statement, Table* table) {
    (void)statement; // Tell the compiler this is intentionally unused for now
    Cursor cursor(table, false); // Point to start of table
    Row row;

    while (!cursor.end_of_table) {
        deserialize_row(cursor.value(), &row);
        print_row(&row);
        cursor.advance();
    }
    return ExecuteResult::SUCCESS;
}

ExecuteResult execute_statement(Statement* statement, Table* table) {
    switch (statement->type) {
        case StatementType::INSERT:
            return execute_insert(statement, table);
        case StatementType::SELECT:
            return execute_select(statement, table);
    }
    return ExecuteResult::SUCCESS;
}

void print_prompt() {
    std::cout << "minidb > ";
}

int main() {
    Table* table = new Table("minidb.db");
    std::string input;

    while (true) {
        print_prompt();
        std::getline(std::cin, input);

        if (input.empty()) continue;

        // Meta commands start with a dot (e.g., .exit)
        if (input[0] == '.') {
            switch (do_meta_command(input, table)) {
                case MetaCommandResult::SUCCESS:
                    continue;
                case MetaCommandResult::UNRECOGNIZED_COMMAND:
                    std::cout << "Unrecognized command '" << input << "'\n";
                    continue;
            }
        }

        Statement statement;
        switch (prepare_statement(input, &statement)) {
            case PrepareResult::SUCCESS:
                break;
            case PrepareResult::SYNTAX_ERROR:
                std::cout << "Syntax error. Could not parse statement.\n";
                continue;
            case PrepareResult::UNRECOGNIZED_STATEMENT:
                std::cout << "Unrecognized keyword at start of '" << input << "'\n";
                continue;
        }

        switch (execute_statement(&statement, table)) {
            case ExecuteResult::SUCCESS:
                std::cout << "Executed.\n";
                break;
            case ExecuteResult::TABLE_FULL:
                std::cout << "Error: Table full.\n";
                break;
        }
    }
}