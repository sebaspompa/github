#pragma once

#include <string>
#include <optional>
#include <vector>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"

using std::optional;
using std::string;
using std::vector;

struct LabelEntity
{
    uint64_t id;
    uint64_t repositoryId;
    string name;
    string description;
};

// schema: ID - REPOSITORY_ID - NAME - DESCRIPTION
struct LabelRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 4;

    static constexpr int ID_INDEX = 0;
    static constexpr int REPOSITORY_ID_INDEX = 1;
    static constexpr int NAME_INDEX = 2;
    static constexpr int DESCRIPTION_INDEX = 3;

    const string filePath;

    Dictionary<uint64_t, LabelEntity> labelsById;
    Dictionary<uint64_t, vector<uint64_t>> repoToLabelIds;

    void indexRepositoryLabel(uint64_t repositoryId, uint64_t labelId)
    {
        if (repoToLabelIds.contains(repositoryId))
        {
            repoToLabelIds[repositoryId].push_back(labelId);
        }
        else
        {
            repoToLabelIds.add(repositoryId, { labelId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            LabelEntity label;

            label.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            label.repositoryId = static_cast<uint64_t>(std::stoull(row[REPOSITORY_ID_INDEX]));
            label.name = row[NAME_INDEX];
            label.description = row[DESCRIPTION_INDEX];

            labelsById.add(label.id, label);

            indexRepositoryLabel(label.repositoryId, label.id);
        });
    }

public:
    LabelRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<LabelEntity> findById(uint64_t id) const
    {
        return labelsById.get(id);
    }

    vector<LabelEntity> findByRepositoryId(uint64_t repositoryId) const
    {
        vector<LabelEntity> result;
        auto labelIds = repoToLabelIds.get(repositoryId);

        if (!labelIds)
        {
            return result;
        }

        for (uint64_t labelId : *labelIds)
        {
            auto label = labelsById.get(labelId);

            if (label)
            {
                result.push_back(*label);
            }
        }

        return result;
    }

    size_t count() const
    {
        return labelsById.count();
    }
};