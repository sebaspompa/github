#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>

#include "src/app/repositories/Database.hpp"
#include "src/sort_algs/HeapSort.hpp"

using std::string;
using std::vector;
using std::uint64_t;

struct PullRequestsViewModel
{
public:
    struct PullRequestData
    {
        PullRequestEntity pullRequest;
        string authorUsername;
        string sourceBranchName;
        string targetBranchName;
        string mergedCommitTitle;
    };

private:
    PullRequestRepository &pullRequestRepository = Database::instance().pullRequestRepository;
    BranchRepository &branchRepository = Database::instance().branchRepository;
    CommitRepository &commitRepository = Database::instance().commitRepository;
    UserRepository &userRepository = Database::instance().userRepository;

    uint64_t repositoryId;
    vector<PullRequestData> pullRequests;

    bool ascending = true;

    void loadPullRequests()
    {
        const vector<PullRequestEntity> repositoryPullRequests = pullRequestRepository.findByRepositoryId(repositoryId);

        pullRequests.clear();

        for (const PullRequestEntity &pullRequest : repositoryPullRequests)
        {
            PullRequestData data;

            data.pullRequest = pullRequest;

            const auto user = userRepository.findById(pullRequest.authorId);
            const auto sourceBranch = branchRepository.findById(pullRequest.sourceBranchId);
            const auto targetBranch = branchRepository.findById(pullRequest.targetBranchId);

            data.authorUsername = user ? user->username : "Desconocido";
            data.sourceBranchName = sourceBranch ? sourceBranch->name : "Desconocida";
            data.targetBranchName = targetBranch ? targetBranch->name : "Desconocida";

            data.mergedCommitTitle = "";

            if (!pullRequest.mergedCommitId.empty())
            {
                const auto commit = commitRepository.findById(pullRequest.mergedCommitId);

                data.mergedCommitTitle = commit ? commit->title : pullRequest.mergedCommitId;
            }

            pullRequests.push_back(data);
        }

        sortPullRequests();
    }

    void sortPullRequests()
    {
        if (ascending)
        {
            HeapSort::sortAscending(pullRequests, [this](const PullRequestData &a, const PullRequestData &b)
            {
                return a.pullRequest.priority < b.pullRequest.priority;
            });

            return;
        }
        
        HeapSort::sortDescending(pullRequests, [this](const PullRequestData &a, const PullRequestData &b)
        {
            return a.pullRequest.priority > b.pullRequest.priority;
        });
    }

public:
    PullRequestsViewModel(uint64_t repositoryId) : repositoryId(repositoryId)
    {
        loadPullRequests();
    }

    const vector<PullRequestData> &getPullRequests() const
    {
        return pullRequests;
    }

    size_t getPullRequestCount() const
    {
        return pullRequests.size();
    }

    bool hasPullRequests() const
    {
        return !pullRequests.empty();
    }

    bool isAscending() const
    {
        return ascending;
    }

    void setAscending(bool value)
    {
        if (ascending == value)
        {
            return;
        }

        ascending = value;
        sortPullRequests();
    }

    uint64_t getRepositoryId() const
    {
        return repositoryId;
    }
};