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

struct IssueEntity
{
    uint64_t repositoryId;
    uint64_t id;
    string title;
    string description;
    uint64_t authorId;
    int priority;
    Date publishDate;
};

// schema: REPOSITORY_ID - ISSUE_ID - TITLE - DESCRIPTION - AUTHOR_ID - PRIORITY - DD - MM - YYYY
struct IssueRepository
{
private:
    // Config
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 9;

    static constexpr int REPOSITORY_ID_INDEX = 0;
    static constexpr int ID_INDEX = 1;
    static constexpr int TITLE_INDEX = 2;
    static constexpr int DESCRIPTION_INDEX = 3;
    static constexpr int AUTHOR_ID_INDEX = 4;
    static constexpr int PRIORITY_INDEX = 5;
    static constexpr int DAY_INDEX = 6;
    static constexpr int MONTH_INDEX = 7;
    static constexpr int YEAR_INDEX = 8;

    const string filePath;

    // DB principal indexado por id del issue
    Dictionary<uint64_t, IssueEntity> issuesById;

    // Mapea: repositoryId -> [issueId]
    Dictionary<uint64_t, vector<uint64_t>> repoToIssueIds;

private:
    void indexRepositoryIssue(uint64_t repositoryId, uint64_t issueId)
    {
        if (repoToIssueIds.contains(repositoryId))
        {
            repoToIssueIds[repositoryId].push_back(issueId);
        }
        else
        {
            repoToIssueIds.add(repositoryId, { issueId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            IssueEntity issue;

            issue.repositoryId = static_cast<uint64_t>(std::stoull(row[REPOSITORY_ID_INDEX]));
            issue.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            issue.title = row[TITLE_INDEX];
            issue.description = row[DESCRIPTION_INDEX];
            issue.authorId = static_cast<uint64_t>(std::stoull(row[AUTHOR_ID_INDEX]));
            issue.priority = std::stoi(row[PRIORITY_INDEX]);
            issue.publishDate.day = std::stoi(row[DAY_INDEX]);
            issue.publishDate.month = std::stoi(row[MONTH_INDEX]);
            issue.publishDate.year = std::stoi(row[YEAR_INDEX]);

            issuesById.add(issue.id, issue);

            indexRepositoryIssue(issue.repositoryId, issue.id);
        });
    }

public:
    IssueRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<IssueEntity> findById(uint64_t id) const
    {
        return issuesById.get(id);
    }

    vector<IssueEntity> findByRepositoryId(uint64_t repositoryId) const
    {
        vector<IssueEntity> result;
        auto issueIds = repoToIssueIds.get(repositoryId);

        if (!issueIds)
        {
            return result;
        }

        for (uint64_t issueId : *issueIds)
        {
            auto issue = issuesById.get(issueId);

            if (issue)
            {
                result.push_back(*issue);
            }
        }

        return result;
    }

    size_t count() const
    {
        return issuesById.count();
    }
};