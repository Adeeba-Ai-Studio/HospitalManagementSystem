#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <mysql.h>
#include <deque>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

/**
 * @file DatabaseManager.h
 * @brief RAII C++17 OOP Wrapper around MySQL 8 C API & Prepared Statements.
 *
 * Manages MYSQL* connection handles and MYSQL_STMT* prepared statement handles
 * safely with constructors, destructors, pointers, and custom exceptions.
 */

struct DbConfig {
    std::string host = "127.0.0.1";
    unsigned int port = 3306;
    std::string user = "root";
    std::string password = "";
    std::string database = "hospital_management_db";

    static DbConfig loadFromFile(const std::string& path);
    bool saveToFile(const std::string& path) const;
};

// Automatically matches bool (MySQL 8+) or my_bool (older MySQL headers)
using MysqlBindBool = std::remove_pointer_t<decltype(MYSQL_BIND{}.is_null)>;

class PreparedStatement {
private:
    MYSQL* conn_;
    MYSQL_STMT* stmt_;
    std::string sql_;

    // Input parameter storage (deque preserves pointer stability on push_back)
    std::vector<MYSQL_BIND> paramBinds_;
    std::deque<long long> intParams_;
    std::deque<double> doubleParams_;
    std::deque<std::string> strParams_;
    std::deque<unsigned long> strLengths_;
    std::deque<MysqlBindBool> nullFlags_;

    // Output result storage
    struct ResultColBuffer {
        std::vector<char> data;
        unsigned long length = 0;
        MysqlBindBool isNull = 0;
        MysqlBindBool error = 0;
    };
    std::vector<MYSQL_BIND> resultBinds_;
    std::vector<ResultColBuffer> resultBuffers_;
    unsigned int columnCount_ = 0;
    bool executed_ = false;
    bool resultBound_ = false;

    void prepareResultBuffers();

public:
    PreparedStatement(MYSQL* conn, const std::string& sql);
    ~PreparedStatement();

    PreparedStatement(const PreparedStatement&) = delete;
    PreparedStatement& operator=(const PreparedStatement&) = delete;

    // Bind input parameters (in order of '?' placeholders)
    void bindInt(int value);
    void bindDouble(double value);
    void bindString(const std::string& value);
    void bindNull();

    // Execute INSERT / UPDATE / DELETE and return affected rows
    unsigned long long executeUpdate();
    long long lastInsertId() const;

    // Execute SELECT and iterate rows
    void executeQuery();
    bool fetchNext();

    // Read column values (0-based index)
    bool isNull(unsigned int colIndex) const;
    std::string getString(unsigned int colIndex) const;
    int getInt(unsigned int colIndex) const;
    double getDouble(unsigned int colIndex) const;
};

class DatabaseManager {
private:
    MYSQL* conn_;
    DbConfig config_;
    bool connected_;

public:
    DatabaseManager();
    explicit DatabaseManager(const DbConfig& config);
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    void setConfig(const DbConfig& config);
    const DbConfig& getConfig() const;

    void connect();
    void disconnect();
    bool isConnected() const;
    bool ping();

    std::unique_ptr<PreparedStatement> prepare(const std::string& sql);
    void executeRaw(const std::string& sql);
    std::string getServerInfo() const;
};

#endif // DATABASE_MANAGER_H
