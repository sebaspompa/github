#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "src/app/repositories/Database.hpp"

using std::string;
using std::vector;
using std::uint64_t;

struct DiscussionsViewModel
{
public:
    struct DiscussionData
    {
        DiscussionEntity discussion;
        string authorUsername;
    };

private:
    DiscussionRepository &discussionRepository = Database::instance().discussionRepository;
    UserRepository &userRepository = Database::instance().userRepository;

    uint64_t repositoryId;
    vector<DiscussionData> discussions;

    void loadDiscussions()
    {
        const vector<DiscussionEntity> repositoryDiscussions = discussionRepository.findByRepositoryId(repositoryId);

        discussions.clear();

        for (const DiscussionEntity &discussion : repositoryDiscussions)
        {
            const auto user = userRepository.findById(discussion.authorId);

            DiscussionData data;

            data.discussion = discussion;
            data.authorUsername = user ? user->username : "Desconocido";

            discussions.push_back(data);
        }
    }

public:
    DiscussionsViewModel(uint64_t repositoryId) : repositoryId(repositoryId)
    {
        loadDiscussions();
    }

    const vector<DiscussionData> &getDiscussions() const
    {
        return discussions;
    }

    size_t getDiscussionCount() const
    {
        return discussions.size();
    }

    bool hasDiscussions() const
    {
        return !discussions.empty();
    }

    uint64_t getRepositoryId() const
    {
        return repositoryId;
    }
};