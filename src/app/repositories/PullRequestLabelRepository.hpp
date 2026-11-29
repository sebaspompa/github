#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"

using std::string;
using std::vector;

struct PullRequestLabelEntity
{
    uint64_t pullRequestId;
    uint64_t labelId;
};

// schema: PULL_REQUEST_ID - LABEL_ID
struct PullRequestLabelRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 2;

    static constexpr int PULL_REQUEST_ID_INDEX = 0;
    static constexpr int LABEL_ID_INDEX = 1;

    const string filePath;

    Dictionary<uint64_t, vector<PullRequestLabelEntity>> pullRequestToLabels;
    Dictionary<uint64_t, vector<PullRequestLabelEntity>> labelToPullRequests;

    size_t associationCount = 0;

    void indexPullRequestLabel(const PullRequestLabelEntity &pullRequestLabel)
    {
        if (pullRequestToLabels.contains(pullRequestLabel.pullRequestId))
        {
            pullRequestToLabels[pullRequestLabel.pullRequestId].push_back(pullRequestLabel);
        }
        else
        {
            pullRequestToLabels.add(pullRequestLabel.pullRequestId, { pullRequestLabel });
        }

        if (labelToPullRequests.contains(pullRequestLabel.labelId))
        {
            labelToPullRequests[pullRequestLabel.labelId].push_back(pullRequestLabel);
        }
        else
        {
            labelToPullRequests.add(pullRequestLabel.labelId, { pullRequestLabel });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            PullRequestLabelEntity pullRequestLabel;

            pullRequestLabel.pullRequestId = static_cast<uint64_t>(std::stoull(row[PULL_REQUEST_ID_INDEX]));
            pullRequestLabel.labelId = static_cast<uint64_t>(std::stoull(row[LABEL_ID_INDEX]));

            indexPullRequestLabel(pullRequestLabel);

            ++associationCount;
        });
    }

public:
    PullRequestLabelRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    vector<PullRequestLabelEntity> findByPullRequestId(uint64_t pullRequestId) const
    {
        auto pullRequestLabels = pullRequestToLabels.get(pullRequestId);

        if (!pullRequestLabels)
        {
            return {};
        }

        return *pullRequestLabels;
    }

    vector<PullRequestLabelEntity> findByLabelId(uint64_t labelId) const
    {
        auto labelPullRequests = labelToPullRequests.get(labelId);

        if (!labelPullRequests)
        {
            return {};
        }

        return *labelPullRequests;
    }

    size_t count() const
    {
        return associationCount;
    }
};