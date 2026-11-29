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

enum class CommentTargetType
{
    Issue, // 0
    PullRequest, // 1
    Discussion // 2
};

struct CommentEntity
{
    uint64_t id;
    uint64_t authorId;
    uint64_t targetId;
    CommentTargetType targetType;
    string content;
    Date publishDate;
};

// schema: ID - AUTHOR_ID - TARGET_ID - TARGET_TYPE - CONTENT - DD - MM - YYYY
struct CommentRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 8;

    static constexpr int ID_INDEX = 0;
    static constexpr int AUTHOR_ID_INDEX = 1;
    static constexpr int TARGET_ID_INDEX = 2;
    static constexpr int TARGET_TYPE_INDEX = 3;
    static constexpr int CONTENT_INDEX = 4;
    static constexpr int DAY_INDEX = 5;
    static constexpr int MONTH_INDEX = 6;
    static constexpr int YEAR_INDEX = 7;

    const string filePath;

    Dictionary<uint64_t, CommentEntity> commentsById;
    Dictionary<uint64_t, vector<uint64_t>> targetToCommentIds;

    void indexTargetComment(uint64_t targetId, uint64_t commentId)
    {
        if (targetToCommentIds.contains(targetId))
        {
            targetToCommentIds[targetId].push_back(commentId);
        }
        else
        {
            targetToCommentIds.add(targetId, { commentId });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            CommentEntity comment;

            comment.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            comment.authorId = static_cast<uint64_t>(std::stoull(row[AUTHOR_ID_INDEX]));
            comment.targetId = static_cast<uint64_t>(std::stoull(row[TARGET_ID_INDEX]));
            comment.targetType = static_cast<CommentTargetType>(std::stoi(row[TARGET_TYPE_INDEX]));
            comment.content = row[CONTENT_INDEX];
            comment.publishDate.day = std::stoi(row[DAY_INDEX]);
            comment.publishDate.month = std::stoi(row[MONTH_INDEX]);
            comment.publishDate.year = std::stoi(row[YEAR_INDEX]);

            commentsById.add(comment.id, comment);

            indexTargetComment(comment.targetId, comment.id);
        });
    }

public:
    CommentRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<CommentEntity> findById(uint64_t id) const
    {
        return commentsById.get(id);
    }

    vector<CommentEntity> findByTarget(uint64_t targetId, CommentTargetType targetType) const
    {
        vector<CommentEntity> result;
        auto commentIds = targetToCommentIds.get(targetId);

        if (!commentIds)
        {
            return result;
        }

        for (uint64_t commentId : *commentIds)
        {
            auto comment = commentsById.get(commentId);

            if (comment && comment->targetType == targetType)
            {
                result.push_back(*comment);
            }
        }

        return result;
    }

    size_t count() const
    {
        return commentsById.count();
    }
};