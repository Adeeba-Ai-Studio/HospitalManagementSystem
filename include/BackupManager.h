#ifndef BACKUP_MANAGER_H
#define BACKUP_MANAGER_H

#include "DSA.h"
#include "DatabaseManager.h"
#include <string>

/**
 * @file BackupManager.h
 * @brief File handling module for exporting, listing, previewing, and restoring backups.
 */
class BackupManager {
private:
    DatabaseManager* db_;
    std::string backupDir_;

    void ensureBackupDir() const;

public:
    BackupManager(DatabaseManager* db, const std::string& backupDir = "backups");

    std::string exportCsvBackup();
    std::string exportSqlBackup();
    DynamicArray<std::string> listBackupFiles() const;
    std::string readBackupPreview(const std::string& filePath, int maxLines = 40) const;
    int restoreSqlBackup(const std::string& filePath);
};

#endif // BACKUP_MANAGER_H
