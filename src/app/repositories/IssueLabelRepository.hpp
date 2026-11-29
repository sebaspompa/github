#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"

using std::string;
using std::vector;

struct IssueLabelEntity
{
    uint64_t issueId;
    uint64_t labelId;
};

// schema: ISSUE_ID - LABEL_ID
struct IssueLabelRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 2;

    static constexpr int ISSUE_ID_INDEX = 0;
    static constexpr int LABEL_ID_INDEX = 1;

    const string filePath;

    Dictionary<uint64_t, vector<IssueLabelEntity>> issueToLabels;
    Dictionary<uint64_t, vector<IssueLabelEntity>> labelToIssues;

    size_t associationCount = 0;

    void indexIssueLabel(const IssueLabelEntity &issueLabel)
    {
        if (issueToLabels.contains(issueLabel.issueId))
        {
            issueToLabels[issueLabel.issueId].push_back(issueLabel);
        }
        else
        {
            issueToLabels.add(issueLabel.issueId, { issueLabel });
        }

        if (labelToIssues.contains(issueLabel.labelId))
        {
            labelToIssues[issueLabel.labelId].push_back(issueLabel);
        }
        else
        {
            labelToIssues.add(issueLabel.labelId, { issueLabel });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            IssueLabelEntity issueLabel;

            issueLabel.issueId = static_cast<uint64_t>(std::stoull(row[ISSUE_ID_INDEX]));
            issueLabel.labelId = static_cast<uint64_t>(std::stoull(row[LABEL_ID_INDEX]));

            indexIssueLabel(issueLabel);

            ++associationCount;
        });
    }

public:
    IssueLabelRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    vector<IssueLabelEntity> findByIssueId(uint64_t issueId) const
    {
        auto issueLabels = issueToLabels.get(issueId);

        if (!issueLabels)
        {
            return {};
        }

        return *issueLabels;
    }

    vector<IssueLabelEntity> findByLabelId(uint64_t labelId) const
    {
        auto labelIssues = labelToIssues.get(labelId);

        if (!labelIssues)
        {
            return {};
        }

        return *labelIssues;
    }

    size_t count() const
    {
        return associationCount;
    }
};