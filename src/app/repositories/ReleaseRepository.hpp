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

struct ReleaseEntity
{
    uint64_t id;
    uint64_t repositoryId;
    uint64_t tagId;
    string title;
    string description;
    Date publishDate;
};

// schema: ID - REPOSITORY_ID - TAG_ID - TITLE - DESCRIPTION - DD - MM - YYYY
struct ReleaseRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 8;

    static constexpr int ID_INDEX = 0;
    static constexpr int REPOSITORY_ID_INDEX = 1;
    static constexpr int TAG_ID_INDEX = 2;
    static constexpr int TITLE_INDEX = 3;
    static constexpr int DESCRIPTION_INDEX = 4;
    static constexpr int DAY_INDEX = 5;
    static constexpr int MONTH_INDEX = 6;
    static constexpr int YEAR_INDEX = 7;

    const string filePath;

    Dictionary<uint64_t, ReleaseEntity> releasesById;
    Dictionary<uint64_t, vector<uint64_t>> repoToReleaseIds;

    void indexRepositoryRelease(uint64_t repositoryId, uint64_t releaseId)
    {
        if (repoToReleaseIds.contains(repositoryId))
        {
            repoToReleaseIds[repositoryId].push_back(releaseId);
        }
        else
        {
            repoToReleaseIds.add(repositoryId, { releaseId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            ReleaseEntity release;

            release.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            release.repositoryId = static_cast<uint64_t>(std::stoull(row[REPOSITORY_ID_INDEX]));
            release.tagId = static_cast<uint64_t>(std::stoull(row[TAG_ID_INDEX]));
            release.title = row[TITLE_INDEX];
            release.description = row[DESCRIPTION_INDEX];
            release.publishDate.day = std::stoi(row[DAY_INDEX]);
            release.publishDate.month = std::stoi(row[MONTH_INDEX]);
            release.publishDate.year = std::stoi(row[YEAR_INDEX]);

            releasesById.add(release.id, release);

            indexRepositoryRelease(release.repositoryId, release.id);
        });
    }

public:
    ReleaseRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<ReleaseEntity> findById(uint64_t id) const
    {
        return releasesById.get(id);
    }

    vector<ReleaseEntity> findByRepositoryId(uint64_t repositoryId) const
    {
        vector<ReleaseEntity> result;
        auto releaseIds = repoToReleaseIds.get(repositoryId);

        if (!releaseIds)
        {
            return result;
        }

        for (uint64_t releaseId : *releaseIds)
        {
            auto release = releasesById.get(releaseId);

            if (release)
            {
                result.push_back(*release);
            }
        }

        return result;
    }

    size_t count() const
    {
        return releasesById.count();
    }
};