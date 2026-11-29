#pragma once

#include <string>
#include <vector>
#include <optional>
#include <stdexcept>
#include <cstdint>

#include "src/app/services/SessionService.hpp"
#include "src/app/services/RepositoryService.hpp"
#include "src/data_structures/LinkedList.hpp"
#include "src/data_structures/Queue.hpp"

using std::optional;
using std::runtime_error;
using std::string;
using std::vector;

struct RepositoryViewModel
{
private:
    uint64_t userId;
    uint64_t repositoryId;
    RepositoryService repositoryService;
    vector<string> pathNavigation;

    LinkedList<IssueEntity> issues;
    Queue<PullRequestEntity> pullRequests;

private:
    uint64_t findBranchIdByName(const string &branchName) const
    {
        for (const BranchEntity &branch : repositoryService.branches())
        {
            if (branch.name == branchName)
            {
                return branch.id;
            }
        }

        throw runtime_error("No se encontró la rama: " + branchName);
    }

public:
    RepositoryViewModel(uint64_t repositoryId)
        : userId(SessionService::instance().session()),
          repositoryId(repositoryId),
          repositoryService(userId, repositoryId)
    {
        loadIssues();
        loadPRs();
    }

    // --- Explorador de Archivos ---

    vector<Entry> getEntries() const
    {
        vector<Entry> entries = repositoryService.entries(pathNavigation);

        if (!pathNavigation.empty())
        {
            entries.push_back(
                {"..",
                 Entry::Type::Directory});
        }

        return entries;
    }

    void open(const string &entryName)
    {
        if (entryName == "..")
        {
            if (!pathNavigation.empty())
            {
                pathNavigation.pop_back();
            }
            return;
        }

        vector<string> fullPath = pathNavigation;
        fullPath.push_back(entryName);

        Entry::Type type = repositoryService.typeOf(fullPath);

        switch (type)
        {
        case Entry::Type::Directory:
            pathNavigation.push_back(entryName);
            break;

        case Entry::Type::File:
            repositoryService.openFile(fullPath);
            break;
        }
    }

    void createDirectory(const string &name) const
    {
        repositoryService.createDirectory(name, pathNavigation);
    }

    void createFile(const string &name) const
    {
        repositoryService.createFile(name, pathNavigation);
    }

    // --- Ramas y Commits ---

    vector<BranchEntity> getBranches() const
    {
        return repositoryService.branches();
    }

    void switchBranch(const string &branchName)
    {
        repositoryService.changeBranchTo(branchName);
    }

    void createBranch(const string &name)
    {
        repositoryService.createBranch(name);
    }

    vector<CommitEntity> getCommits() const
    {
        return repositoryService.getLog();
    }

    Log commitsByTitle(bool ascending)
    {
        return repositoryService.commitsByTitle(ascending);
    }

    Log getLog() const
    {
        return repositoryService.getLog();
    }

    void createCommit(const string &title)
    {
        repositoryService.createCommit(title);
    }

    // --- Issues ---

    void loadIssues()
    {
        repositoryService.loadIssues(
            [this](const IssueEntity &issue)
            {
                issues.append(issue);
            });
    }

    vector<IssueEntity> getIssues() const
    {
        return repositoryService.getIssues();
    }

    void createIssue(const string &title, const string &description, int priority)
    {
        IssueEntity created = repositoryService.createIssue(title, description, priority);
        issues.append(created);
    }

    // --- Pull Requests ---

    void loadPRs()
    {
        repositoryService.loadPullRequests(
            [this](const PullRequestEntity &pr)
            {
                pullRequests.enqueue(pr);
            });
    }

    vector<PullRequestEntity> getPullRequests() const
    {
        return repositoryService.getPullRequests();
    }

    void createPullRequest(
        const string &title,
        const string &description,
        const string &sourceBranchName,
        const string &targetBranchName,
        int priority)
    {
        uint64_t sourceBranchId = findBranchIdByName(sourceBranchName);
        uint64_t targetBranchId = findBranchIdByName(targetBranchName);

        PullRequestEntity created = repositoryService.createPullRequest(
            title,
            description,
            sourceBranchId,
            targetBranchId,
            priority);

        pullRequests.enqueue(created);
    }

    // --- Discussions ---

    vector<DiscussionEntity> getDiscussions() const
    {
        return repositoryService.getDiscussions();
    }

    void createDiscussion(const string &content, const Date &publishDate)
    {
        repositoryService.createDiscussion(userId, content, publishDate);
    }

    string getAuthorName(uint64_t authorId) const
    {
        auto user = Database::instance().userRepository.findById(authorId);
        return user ? user->name : "UNKNOWN";
    }
};
