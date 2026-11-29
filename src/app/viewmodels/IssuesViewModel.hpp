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

struct IssuesViewModel
{
public:
    struct IssueData
    {
        IssueEntity issue;
        string authorUsername;
    };
private:

    IssueRepository &issueRepository = Database::instance().issueRepository;
    UserRepository &userRepository = Database::instance().userRepository;
    
    uint64_t repositoryId;
    vector<IssueData> issues;

    bool ascending = true;

    void loadIssues()
    {
        const vector<IssueEntity> repositoryIssues = issueRepository.findByRepositoryId(repositoryId);

        issues.clear();

        for (const IssueEntity &issue : repositoryIssues)
        {
            const auto user = userRepository.findById(issue.authorId);

            const string username = user ? user->username : "Desconocido";

            issues.push_back({ issue, username });
        }

        sortIssues();
    }

    void sortIssues()
    {
        if (ascending)
        {
            HeapSort::sortAscending(issues, [this](const IssueData &a, const IssueData &b)
            {
                return a.issue.priority < b.issue.priority;
            });

            return;
        }
        
        HeapSort::sortDescending(issues, [this](const IssueData &a, const IssueData &b)
        {
            return a.issue.priority > b.issue.priority;
        });
    }

public:
    IssuesViewModel(uint64_t repositoryId) : repositoryId(repositoryId)
    {
        loadIssues();
    }

    const vector<IssueData> &getIssues() const
    {
        return issues;
    }

    size_t getIssueCount() const
    {
        return issues.size();
    }

    bool hasIssues() const
    {
        return !issues.empty();
    }

    bool isAscending() const
    {
        return ascending;
    }

    void setAscending(bool value)
    {
        if (ascending == value) { return; }

        ascending = value;
        sortIssues();
    }

    uint64_t getRepositoryId() const
    {
        return repositoryId;
    }
};