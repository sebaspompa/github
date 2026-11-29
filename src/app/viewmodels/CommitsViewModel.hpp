#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "src/app/repositories/Database.hpp"

using std::string;
using std::vector;
using std::uint64_t;

struct CommitsViewModel
{
private:
    CommitRepository &commitRepository = Database::instance().commitRepository;
    UserRepository &userRepository = Database::instance().userRepository;

    uint64_t repositoryId;

    vector<CommitEntity> commits;
    vector<string> authorUsernames;

    void loadCommits()
    {
        commits = commitRepository.findByRepositoryId(repositoryId);

        authorUsernames.clear();

        for (const CommitEntity& commit : commits)
        {
            const auto user = userRepository.findById(commit.authorId);

            authorUsernames.push_back( user ? user->username : "Desconocido" );
        }
    }

public:
    CommitsViewModel(uint64_t repositoryId) : repositoryId(repositoryId)
    {
        loadCommits();
    }

    const vector<CommitEntity>& getCommits() const
    {
        return commits;
    }

    const string& getAuthorUsername(size_t index) const
    {
        return authorUsernames[index];
    }

    size_t getCommitCount() const
    {
        return commits.size();
    }

    bool hasCommits() const
    {
        return !commits.empty();
    }

    uint64_t getRepositoryId() const
    {
        return repositoryId;
    }
};