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

enum class PullRequestState
{
    Open,
    Closed,
    Merged
};

struct PullRequestEntity
{
    uint64_t repositoryId;
    uint64_t id;
    string title;
    string description;
    uint64_t authorId;
    uint64_t targetBranchId;
    uint64_t sourceBranchId;
    string mergedCommitId;
    int priority;
    PullRequestState state;
    Date publishDate;
};

// schema: REPOSITORY_ID - PR_ID - TITLE - DESCRIPTION - AUTHOR_ID - TARGET_BRANCH_ID - SOURCE_BRANCH_ID - MERGED_COMMIT_ID - PRIORITY - STATE - DD - MM - YYYY
struct PullRequestRepository
{
private:
    // Config
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 13;

    static constexpr int REPOSITORY_ID_INDEX = 0;
    static constexpr int ID_INDEX = 1;
    static constexpr int TITLE_INDEX = 2;
    static constexpr int DESCRIPTION_INDEX = 3;
    static constexpr int AUTHOR_ID_INDEX = 4;
    static constexpr int TARGET_BRANCH_ID_INDEX = 5;
    static constexpr int SOURCE_BRANCH_ID_INDEX = 6;
    static constexpr int MERGED_COMMIT_ID_INDEX = 7;
    static constexpr int PRIORITY_INDEX = 8;
    static constexpr int STATE_INDEX = 9;
    static constexpr int DAY_INDEX = 10;
    static constexpr int MONTH_INDEX = 11;
    static constexpr int YEAR_INDEX = 12;

    const string filePath;

    // DB principal indexado por id del pull request
    Dictionary<uint64_t, PullRequestEntity> pullRequestsById;

    // Mapea: repositoryId -> [pullRequestId]
    Dictionary<uint64_t, vector<uint64_t>> repoToPullRequestIds;

private:
    void indexRepositoryPullRequest(uint64_t repositoryId, uint64_t pullRequestId)
    {
        if (repoToPullRequestIds.contains(repositoryId))
        {
            repoToPullRequestIds[repositoryId].push_back(pullRequestId);
        }
        else
        {
            repoToPullRequestIds.add(repositoryId, { pullRequestId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            PullRequestEntity pr;

            pr.repositoryId = static_cast<uint64_t>(std::stoull(row[REPOSITORY_ID_INDEX]));
            pr.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            pr.title = row[TITLE_INDEX];
            pr.description = row[DESCRIPTION_INDEX];
            pr.authorId = static_cast<uint64_t>(std::stoull(row[AUTHOR_ID_INDEX]));
            pr.targetBranchId = static_cast<uint64_t>(std::stoull(row[TARGET_BRANCH_ID_INDEX]));
            pr.sourceBranchId = static_cast<uint64_t>(std::stoull(row[SOURCE_BRANCH_ID_INDEX]));
            pr.mergedCommitId = row[MERGED_COMMIT_ID_INDEX];
            pr.priority = std::stoi(row[PRIORITY_INDEX]);
            pr.state = static_cast<PullRequestState>(std::stoi(row[STATE_INDEX]));
            pr.publishDate.day = std::stoi(row[DAY_INDEX]);
            pr.publishDate.month = std::stoi(row[MONTH_INDEX]);
            pr.publishDate.year = std::stoi(row[YEAR_INDEX]);

            pullRequestsById.add(pr.id, pr);

            indexRepositoryPullRequest(pr.repositoryId, pr.id);
        });
    }

public:
    PullRequestRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<PullRequestEntity> findById(uint64_t id) const
    {
        return pullRequestsById.get(id);
    }

    vector<PullRequestEntity> findByRepositoryId(uint64_t repositoryId) const
    {
        vector<PullRequestEntity> result;
        auto pullRequestIds = repoToPullRequestIds.get(repositoryId);

        if (!pullRequestIds)
        {
            return result;
        }

        for (uint64_t pullRequestId : *pullRequestIds)
        {
            auto pr = pullRequestsById.get(pullRequestId);

            if (pr)
            {
                result.push_back(*pr);
            }
        }

        return result;
    }

    size_t count() const
    {
        return pullRequestsById.count();
    }
};