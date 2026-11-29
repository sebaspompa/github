#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <optional>

#include "src/app/repositories/Database.hpp"

using std::string;
using std::vector;
using std::uint64_t;
using std::optional;

struct DiscussionViewModel
{
public:
    struct CommentData
    {
        CommentEntity comment;
        string authorUsername;
    };

private:
    DiscussionRepository &discussionRepository = Database::instance().discussionRepository;
    CommentRepository &commentRepository = Database::instance().commentRepository;
    UserRepository &userRepository = Database::instance().userRepository;

    uint64_t discussionId;

    optional<DiscussionEntity> discussion;
    string authorUsername;

    vector<CommentData> comments;

    void loadDiscussion()
    {
        discussion = discussionRepository.findById(discussionId);

        if (!discussion) { return; }

        const auto user = userRepository.findById(discussion->authorId);
        authorUsername = user ? user->username : "Desconocido";

        loadComments();
    }

    void loadComments()
    {
        const vector<CommentEntity> discussionComments = commentRepository.findByTarget(discussionId, CommentTargetType::Discussion);

        comments.clear();

        for (const CommentEntity &comment : discussionComments)
        {
            const auto user = userRepository.findById(comment.authorId);

            CommentData data;
            data.comment = comment;
            data.authorUsername = user ? user->username : "Desconocido";

            comments.push_back(data);
        }
    }

public:
    DiscussionViewModel(uint64_t discussionId) : discussionId(discussionId)
    {
        loadDiscussion();
    }

    bool hasDiscussion() const
    {
        return discussion.has_value();
    }

    const DiscussionEntity& getDiscussion() const
    {
        return discussion.value();
    }

    const string& getAuthorUsername() const
    {
        return authorUsername;
    }

    const vector<CommentData>& getComments() const
    {
        return comments;
    }

    size_t getCommentCount() const
    {
        return comments.size();
    }

    bool hasComments() const
    {
        return !comments.empty();
    }

    uint64_t getDiscussionId() const
    {
        return discussionId;
    }
};