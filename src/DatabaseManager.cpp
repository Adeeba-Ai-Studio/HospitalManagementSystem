#include "DatabaseManager.h"
#include "Exceptions.h"
#include "Utils.h"
#include <cstring>
#include <fstream>
#include <sstream>

// ============================================================================
// DbConfig
// ============================================================================
DbConfig DbConfig::loadFromFile(const std::string& path) {
    DbConfig cfg;
    std::ifstream in(path);
    if (!in.is_open()) {
        return cfg; // Return defaults if file does not exist yet
    }
    std::string line;
    while (std::getline(in, line)) {
        line = Utils::trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = Utils::toLower(Utils::trim(line.substr(0, eq)));
        std::string val = Utils::trim(line.substr(eq + 1));
        if (key == "host") cfg.host = val;
        else if (key == "port" && !val.empty()) {
            try { cfg.port = static_cast<unsigned int>(std::stoul(val)); } catch (...) {}
        }
        else if (key == "user") cfg.user = val;
        else if (key == "password") cfg.password = val;
        else if (key == "database") cfg.database = val;
    }
    return cfg;
}

bool DbConfig::saveToFile(const std::string& path) const {
    std::ofstream out(path);
    if (!out.is_open()) return false;
    out << "host=" << host << "\n"
        << "port=" << port << "\n"
        << "user=" << user << "\n"
        << "password=" << password << "\n"
        << "database=" << database << "\n";
    return out.good();
}

// ============================================================================
// PreparedStatement
// ============================================================================
PreparedStatement::PreparedStatement(MYSQL* conn, const std::string& sql)
    : conn_(conn), stmt_(nullptr), sql_(sql) {
    if (!conn_) {
        throw DatabaseException("Cannot prepare statement: database is not connected.");
    }
    stmt_ = mysql_stmt_init(conn_);
    if (!stmt_) {
        throw DatabaseException(std::string("mysql_stmt_init failed: ") + mysql_error(conn_));
    }
    if (mysql_stmt_prepare(stmt_, sql_.c_str(), static_cast<unsigned long>(sql_.size())) != 0) {
        std::string err = mysql_stmt_error(stmt_);
        mysql_stmt_close(stmt_);
        stmt_ = nullptr;
        throw DatabaseException("Failed to prepare SQL [" + sql_ + "]: " + err);
    }
}

PreparedStatement::~PreparedStatement() {
    if (stmt_) {
        mysql_stmt_free_result(stmt_);
        mysql_stmt_close(stmt_);
        stmt_ = nullptr;
    }
}

void PreparedStatement::bindInt(int value) {
    intParams_.push_back(static_cast<long long>(value));
    nullFlags_.push_back(0);
    MYSQL_BIND bind{};
    std::memset(&bind, 0, sizeof(bind));
    bind.buffer_type = MYSQL_TYPE_LONGLONG;
    bind.buffer = &intParams_.back();
    bind.is_null = &nullFlags_.back();
    paramBinds_.push_back(bind);
}

void PreparedStatement::bindDouble(double value) {
    doubleParams_.push_back(value);
    nullFlags_.push_back(0);
    MYSQL_BIND bind{};
    std::memset(&bind, 0, sizeof(bind));
    bind.buffer_type = MYSQL_TYPE_DOUBLE;
    bind.buffer = &doubleParams_.back();
    bind.is_null = &nullFlags_.back();
    paramBinds_.push_back(bind);
}

void PreparedStatement::bindString(const std::string& value) {
    strParams_.push_back(value);
    strLengths_.push_back(static_cast<unsigned long>(strParams_.back().size()));
    nullFlags_.push_back(0);
    MYSQL_BIND bind{};
    std::memset(&bind, 0, sizeof(bind));
    bind.buffer_type = MYSQL_TYPE_STRING;
    // Empty string still needs a valid non-null buffer pointer
    bind.buffer = strParams_.back().empty()
        ? const_cast<char*>("")
        : const_cast<char*>(strParams_.back().data());
    bind.buffer_length = strLengths_.back();
    bind.length = &strLengths_.back();
    bind.is_null = &nullFlags_.back();
    paramBinds_.push_back(bind);
}

void PreparedStatement::bindNull() {
    nullFlags_.push_back(1);
    MYSQL_BIND bind{};
    std::memset(&bind, 0, sizeof(bind));
    bind.buffer_type = MYSQL_TYPE_NULL;
    bind.is_null = &nullFlags_.back();
    paramBinds_.push_back(bind);
}

unsigned long long PreparedStatement::executeUpdate() {
    unsigned long expected = mysql_stmt_param_count(stmt_);
    if (expected != paramBinds_.size()) {
        throw DatabaseException("Parameter count mismatch: expected " +
                                std::to_string(expected) + ", got " +
                                std::to_string(paramBinds_.size()));
    }
    if (!paramBinds_.empty()) {
        if (mysql_stmt_bind_param(stmt_, paramBinds_.data()) != 0) {
            throw DatabaseException(std::string("mysql_stmt_bind_param failed: ") + mysql_stmt_error(stmt_));
        }
    }
    if (mysql_stmt_execute(stmt_) != 0) {
        throw DatabaseException(std::string("mysql_stmt_execute failed: ") + mysql_stmt_error(stmt_));
    }
    executed_ = true;
    return static_cast<unsigned long long>(mysql_stmt_affected_rows(stmt_));
}

long long PreparedStatement::lastInsertId() const {
    return static_cast<long long>(mysql_stmt_insert_id(stmt_));
}

void PreparedStatement::prepareResultBuffers() {
    MYSQL_RES* meta = mysql_stmt_result_metadata(stmt_);
    if (!meta) {
        columnCount_ = 0;
        return;
    }
    columnCount_ = mysql_num_fields(meta);
    mysql_free_result(meta);

    resultBinds_.assign(columnCount_, MYSQL_BIND{});
    resultBuffers_.resize(columnCount_);

    const size_t kBufSize = 4096;
    for (unsigned int i = 0; i < columnCount_; ++i) {
        resultBuffers_[i].data.assign(kBufSize, '\0');
        resultBuffers_[i].length = 0;
        resultBuffers_[i].isNull = 0;
        resultBuffers_[i].error = 0;

        std::memset(&resultBinds_[i], 0, sizeof(MYSQL_BIND));
        resultBinds_[i].buffer_type = MYSQL_TYPE_STRING;
        resultBinds_[i].buffer = resultBuffers_[i].data.data();
        resultBinds_[i].buffer_length = static_cast<unsigned long>(kBufSize - 1);
        resultBinds_[i].length = &resultBuffers_[i].length;
        resultBinds_[i].is_null = &resultBuffers_[i].isNull;
        resultBinds_[i].error = &resultBuffers_[i].error;
    }

    if (columnCount_ > 0) {
        if (mysql_stmt_bind_result(stmt_, resultBinds_.data()) != 0) {
            throw DatabaseException(std::string("mysql_stmt_bind_result failed: ") + mysql_stmt_error(stmt_));
        }
        if (mysql_stmt_store_result(stmt_) != 0) {
            throw DatabaseException(std::string("mysql_stmt_store_result failed: ") + mysql_stmt_error(stmt_));
        }
    }
    resultBound_ = true;
}

void PreparedStatement::executeQuery() {
    unsigned long expected = mysql_stmt_param_count(stmt_);
    if (expected != paramBinds_.size()) {
        throw DatabaseException("Parameter count mismatch: expected " +
                                std::to_string(expected) + ", got " +
                                std::to_string(paramBinds_.size()));
    }
    if (!paramBinds_.empty()) {
        if (mysql_stmt_bind_param(stmt_, paramBinds_.data()) != 0) {
            throw DatabaseException(std::string("mysql_stmt_bind_param failed: ") + mysql_stmt_error(stmt_));
        }
    }
    if (mysql_stmt_execute(stmt_) != 0) {
        throw DatabaseException(std::string("mysql_stmt_execute failed: ") + mysql_stmt_error(stmt_));
    }
    executed_ = true;
    prepareResultBuffers();
}

bool PreparedStatement::fetchNext() {
    if (!executed_ || !resultBound_) return false;
    int rc = mysql_stmt_fetch(stmt_);
    if (rc == 0) {
        return true;
    }
    if (rc == MYSQL_DATA_TRUNCATED) {
        // Resize any truncated column buffers and re-fetch that column
        for (unsigned int i = 0; i < columnCount_; ++i) {
            if (resultBuffers_[i].error && resultBuffers_[i].length >= resultBuffers_[i].data.size()) {
                size_t needed = static_cast<size_t>(resultBuffers_[i].length) + 1;
                resultBuffers_[i].data.assign(needed, '\0');
                MYSQL_BIND singleBind{};
                std::memset(&singleBind, 0, sizeof(singleBind));
                singleBind.buffer_type = MYSQL_TYPE_STRING;
                singleBind.buffer = resultBuffers_[i].data.data();
                singleBind.buffer_length = static_cast<unsigned long>(needed - 1);
                singleBind.length = &resultBuffers_[i].length;
                singleBind.is_null = &resultBuffers_[i].isNull;
                mysql_stmt_fetch_column(stmt_, &singleBind, i, 0);
            }
        }
        return true;
    }
    if (rc == MYSQL_NO_DATA) {
        return false;
    }
    throw DatabaseException(std::string("mysql_stmt_fetch failed: ") + mysql_stmt_error(stmt_));
}

bool PreparedStatement::isNull(unsigned int colIndex) const {
    if (colIndex >= columnCount_) {
        throw DatabaseException("Column index out of range in PreparedStatement::isNull.");
    }
    return resultBuffers_[colIndex].isNull != 0;
}

std::string PreparedStatement::getString(unsigned int colIndex) const {
    if (colIndex >= columnCount_) {
        throw DatabaseException("Column index out of range in PreparedStatement::getString.");
    }
    if (resultBuffers_[colIndex].isNull) return "";
    size_t len = static_cast<size_t>(resultBuffers_[colIndex].length);
    if (len >= resultBuffers_[colIndex].data.size()) {
        len = resultBuffers_[colIndex].data.size() - 1;
    }
    return std::string(resultBuffers_[colIndex].data.data(), len);
}

int PreparedStatement::getInt(unsigned int colIndex) const {
    std::string val = getString(colIndex);
    if (val.empty()) return 0;
    try {
        return std::stoi(val);
    } catch (...) {
        return 0;
    }
}

double PreparedStatement::getDouble(unsigned int colIndex) const {
    std::string val = getString(colIndex);
    if (val.empty()) return 0.0;
    try {
        return std::stod(val);
    } catch (...) {
        return 0.0;
    }
}

// ============================================================================
// DatabaseManager
// ============================================================================
DatabaseManager::DatabaseManager() : conn_(nullptr), connected_(false) {}

DatabaseManager::DatabaseManager(const DbConfig& config)
    : conn_(nullptr), config_(config), connected_(false) {}

DatabaseManager::~DatabaseManager() {
    disconnect();
}

void DatabaseManager::setConfig(const DbConfig& config) {
    config_ = config;
}

const DbConfig& DatabaseManager::getConfig() const {
    return config_;
}

void DatabaseManager::connect() {
    disconnect();
    conn_ = mysql_init(nullptr);
    if (!conn_) {
        throw DatabaseException("mysql_init() failed to allocate connection handle.");
    }

    unsigned int timeout = 5;
    mysql_options(conn_, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);

    if (!mysql_real_connect(conn_,
                            config_.host.c_str(),
                            config_.user.c_str(),
                            config_.password.c_str(),
                            config_.database.c_str(),
                            config_.port,
                            nullptr,
                            0)) {
        std::string err = mysql_error(conn_);
        mysql_close(conn_);
        conn_ = nullptr;
        throw DatabaseException("Unable to connect to MySQL (" + config_.host + ":" +
                                std::to_string(config_.port) + "/" + config_.database + "): " + err);
    }

    mysql_set_character_set(conn_, "utf8mb4");
    connected_ = true;
}

void DatabaseManager::disconnect() {
    if (conn_) {
        mysql_close(conn_);
        conn_ = nullptr;
    }
    connected_ = false;
}

bool DatabaseManager::isConnected() const {
    return connected_ && conn_ != nullptr;
}

bool DatabaseManager::ping() {
    if (!isConnected()) return false;
    if (mysql_ping(conn_) != 0) {
        connected_ = false;
        return false;
    }
    return true;
}

std::unique_ptr<PreparedStatement> DatabaseManager::prepare(const std::string& sql) {
    if (!isConnected()) {
        throw DatabaseException("No active MySQL connection.");
    }
    return std::make_unique<PreparedStatement>(conn_, sql);
}

void DatabaseManager::executeRaw(const std::string& sql) {
    if (!isConnected()) {
        throw DatabaseException("No active MySQL connection.");
    }
    if (mysql_query(conn_, sql.c_str()) != 0) {
        throw DatabaseException(std::string("SQL execution failed: ") + mysql_error(conn_));
    }
    // Drain any result sets just in case
    MYSQL_RES* res = mysql_store_result(conn_);
    if (res) mysql_free_result(res);
}

std::string DatabaseManager::getServerInfo() const {
    if (!isConnected()) return "Disconnected";
    const char* info = mysql_get_server_info(conn_);
    return info ? std::string(info) : "Unknown";
}
