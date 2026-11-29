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

struct DiscussionEntity
{
    uint64_t repositoryId;
    uint64_t id;
    string content;
    uint64_t authorId;
    Date publishDate;
};

// schema: REPOSITORY_ID - ID - CONTENT - AUTHOR_ID - DD - MM - YYYY
struct DiscussionRepository
{
private:
    // Config
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 7;

    static constexpr int REPOSITORY_ID_INDEX = 0;
    static constexpr int ID_INDEX = 1;
    static constexpr int CONTENT_INDEX = 2;
    static constexpr int AUTHOR_ID_INDEX = 3;
    static constexpr int DAY_INDEX = 4;
    static constexpr int MONTH_INDEX = 5;
    static constexpr int YEAR_INDEX = 6;

    const string filePath;

    // DB principal indexado por id de la discusion
    Dictionary<uint64_t, DiscussionEntity> discussionsById;

    // Mapea: repositoryId -> [discussionId]
    Dictionary<uint64_t, vector<uint64_t>> repoToDiscussionIds;

private:
    void indexRepositoryDiscussion(uint64_t repositoryId, uint64_t discussionId)
    {
        if (repoToDiscussionIds.contains(repositoryId))
        {
            repoToDiscussionIds[repositoryId].push_back(discussionId);
        }
        else
        {
            repoToDiscussionIds.add(repositoryId, { discussionId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            DiscussionEntity discussion;

            discussion.repositoryId = static_cast<uint64_t>(std::stoull(row[REPOSITORY_ID_INDEX]));
            discussion.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            discussion.content = row[CONTENT_INDEX];
            discussion.authorId = static_cast<uint64_t>(std::stoull(row[AUTHOR_ID_INDEX]));
            discussion.publishDate.day = std::stoi(row[DAY_INDEX]);
            discussion.publishDate.month = std::stoi(row[MONTH_INDEX]);
            discussion.publishDate.year = std::stoi(row[YEAR_INDEX]);

            discussionsById.add(discussion.id, discussion);

            indexRepositoryDiscussion(discussion.repositoryId, discussion.id);
        });
    }

public:
    DiscussionRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<DiscussionEntity> findById(uint64_t id) const
    {
        return discussionsById.get(id);
    }

    vector<DiscussionEntity> findByRepositoryId(uint64_t repositoryId) const
    {
        vector<DiscussionEntity> result;
        auto discussionIds = repoToDiscussionIds.get(repositoryId);

        if (!discussionIds)
        {
            return result;
        }

        for (uint64_t discussionId : *discussionIds)
        {
            auto discussion = discussionsById.get(discussionId);

            if (discussion)
            {
                result.push_back(*discussion);
            }
        }

        return result;
    }

    size_t count() const
    {
        return discussionsById.count();
    }
};