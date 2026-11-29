#pragma once

#include <string>
#include <optional>
#include <vector>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"
#include "src/app/models/Date.hpp"

using std::optional;
using std::string;
using std::vector;

struct CommitEntity
{
    uint64_t repositoryId;
    string id;
    string title;
    string message;
    uint64_t authorId;
    string parentCommitId;
    Date publishDate;
};

// schema: REPOSITORY_ID - COMMIT_ID - TITLE - MESSAGE - AUTHOR_ID - PARENT_COMMIT_ID - DD - MM - YYYY
struct CommitRepository
{
private:
    // Config
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 9;

    static constexpr int REPOSITORY_ID_INDEX = 0;
    static constexpr int ID_INDEX = 1;
    static constexpr int TITLE_INDEX = 2;
    static constexpr int MESSAGE_INDEX = 3;
    static constexpr int AUTHOR_ID_INDEX = 4;
    static constexpr int PARENT_COMMIT_ID_INDEX = 5;
    static constexpr int DAY_INDEX = 6;
    static constexpr int MONTH_INDEX = 7;
    static constexpr int YEAR_INDEX = 8;

    const string filePath;

    // DB principal indexado por id del commit
    Dictionary<string, CommitEntity> commitsById;

    // Mapea: repositoryId -> [commitId]
    Dictionary<uint64_t, vector<string>> repoToCommitIds;

private:
    void indexRepositoryCommit(uint64_t repositoryId, const string &commitId)
    {
        if (repoToCommitIds.contains(repositoryId))
        {
            repoToCommitIds[repositoryId].push_back(commitId);
        }
        else
        {
            repoToCommitIds.add(repositoryId, { commitId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            CommitEntity commit;

            commit.repositoryId = static_cast<uint64_t>(std::stoull(row[REPOSITORY_ID_INDEX]));
            commit.id = row[ID_INDEX];
            commit.title = row[TITLE_INDEX];
            commit.message = row[MESSAGE_INDEX];
            commit.authorId = static_cast<uint64_t>(std::stoull(row[AUTHOR_ID_INDEX]));
            commit.parentCommitId = row[PARENT_COMMIT_ID_INDEX];
            commit.publishDate.day = std::stoi(row[DAY_INDEX]);
            commit.publishDate.month = std::stoi(row[MONTH_INDEX]);
            commit.publishDate.year = std::stoi(row[YEAR_INDEX]);

            commitsById.add(commit.id, commit);

            indexRepositoryCommit(commit.repositoryId, commit.id);
        });
    }

public:
    CommitRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<CommitEntity> findById(const string &id) const
    {
        return commitsById.get(id);
    }

    vector<CommitEntity> findByRepositoryId(uint64_t repositoryId) const
    {
        vector<CommitEntity> result;
        auto commitIds = repoToCommitIds.get(repositoryId);

        if (!commitIds)
        {
            return result;
        }

        for (const string &commitId : *commitIds)
        {
            auto commit = commitsById.get(commitId);

            if (commit)
            {
                result.push_back(*commit);
            }
        }

        return result;
    }

    size_t count() const
    {
        return commitsById.count();
    }
};