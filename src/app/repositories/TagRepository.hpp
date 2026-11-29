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

struct TagEntity
{
    uint64_t id;
    uint64_t repositoryId;
    string name;
    string commitId;
};

// schema: ID - REPOSITORY_ID - NAME - COMMIT_ID
struct TagRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 4;

    static constexpr int ID_INDEX = 0;
    static constexpr int REPOSITORY_ID_INDEX = 1;
    static constexpr int NAME_INDEX = 2;
    static constexpr int COMMIT_ID_INDEX = 3;

    const string filePath;

    Dictionary<uint64_t, TagEntity> tagsById;
    Dictionary<uint64_t, vector<uint64_t>> repoToTagIds;

    void indexRepositoryTag(uint64_t repositoryId, uint64_t tagId)
    {
        if (repoToTagIds.contains(repositoryId))
        {
            repoToTagIds[repositoryId].push_back(tagId);
        }
        else
        {
            repoToTagIds.add(repositoryId, { tagId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            TagEntity tag;

            tag.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            tag.repositoryId = static_cast<uint64_t>(std::stoull(row[REPOSITORY_ID_INDEX]));
            tag.name = row[NAME_INDEX];
            tag.commitId = row[COMMIT_ID_INDEX];

            tagsById.add(tag.id, tag);

            indexRepositoryTag(tag.repositoryId, tag.id);
        });
    }

public:
    TagRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<TagEntity> findById(uint64_t id) const
    {
        return tagsById.get(id);
    }

    vector<TagEntity> findByRepositoryId(uint64_t repositoryId) const
    {
        vector<TagEntity> result;
        auto tagIds = repoToTagIds.get(repositoryId);

        if (!tagIds)
        {
            return result;
        }

        for (uint64_t tagId : *tagIds)
        {
            auto tag = tagsById.get(tagId);

            if (tag)
            {
                result.push_back(*tag);
            }
        }

        return result;
    }

    size_t count() const
    {
        return tagsById.count();
    }
};