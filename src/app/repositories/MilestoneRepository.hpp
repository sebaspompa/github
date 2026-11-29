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

struct MilestoneEntity
{
    uint64_t id;
    uint64_t repositoryId;
    string title;
    string description;
    Date dueDate;
};

// schema: ID - REPOSITORY_ID - TITLE - DESCRIPTION - DD - MM - YYYY
struct MilestoneRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 7;

    static constexpr int ID_INDEX = 0;
    static constexpr int REPOSITORY_ID_INDEX = 1;
    static constexpr int TITLE_INDEX = 2;
    static constexpr int DESCRIPTION_INDEX = 3;
    static constexpr int DAY_INDEX = 4;
    static constexpr int MONTH_INDEX = 5;
    static constexpr int YEAR_INDEX = 6;

    const string filePath;

    Dictionary<uint64_t, MilestoneEntity> milestonesById;
    Dictionary<uint64_t, vector<uint64_t>> repoToMilestoneIds;

    void indexRepositoryMilestone(uint64_t repositoryId, uint64_t milestoneId)
    {
        if (repoToMilestoneIds.contains(repositoryId))
        {
            repoToMilestoneIds[repositoryId].push_back(milestoneId);
        }
        else
        {
            repoToMilestoneIds.add(repositoryId, { milestoneId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            MilestoneEntity milestone;

            milestone.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            milestone.repositoryId = static_cast<uint64_t>(std::stoull(row[REPOSITORY_ID_INDEX]));
            milestone.title = row[TITLE_INDEX];
            milestone.description = row[DESCRIPTION_INDEX];
            milestone.dueDate.day = std::stoi(row[DAY_INDEX]);
            milestone.dueDate.month = std::stoi(row[MONTH_INDEX]);
            milestone.dueDate.year = std::stoi(row[YEAR_INDEX]);

            milestonesById.add(milestone.id, milestone);

            indexRepositoryMilestone(milestone.repositoryId, milestone.id);
        });
    }

public:
    MilestoneRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<MilestoneEntity> findById(uint64_t id) const
    {
        return milestonesById.get(id);
    }

    vector<MilestoneEntity> findByRepositoryId(uint64_t repositoryId) const
    {
        vector<MilestoneEntity> result;
        auto milestoneIds = repoToMilestoneIds.get(repositoryId);

        if (!milestoneIds)
        {
            return result;
        }

        for (uint64_t milestoneId : *milestoneIds)
        {
            auto milestone = milestonesById.get(milestoneId);

            if (milestone)
            {
                result.push_back(*milestone);
            }
        }

        return result;
    }

    size_t count() const
    {
        return milestonesById.count();
    }
};