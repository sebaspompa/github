#pragma once

#include <string>
#include <vector>
#include <optional>
#include <functional>
#include <algorithm>
#include <stdexcept>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <cstdint>

#include "src/app/services/Git.hpp"
#include "src/app/AppContext.hpp"
#include "src/app/models/Entry.hpp"
#include "src/app/repositories/Database.hpp"

using std::function;
using std::ofstream;
using std::optional;
using std::runtime_error;
using std::string;
using std::vector;

namespace fs = std::filesystem;

struct RepositoryService
{
private:
    const uint64_t userId;
    const uint64_t repositoryId;

    const fs::path projectRootPath = fs::path(PROJECT_ROOT);
    const fs::path rootPath = projectRootPath / "storage" / "repositories" / std::to_string(userId) / std::to_string(repositoryId);

    Git git;

private:
    fs::path buildPath(const vector<string> &directoryNav) const
    {
        fs::path path = rootPath;

        for (const string &directoryName : directoryNav)
        {
            path /= directoryName;
        }

        return path;
    }

    static string toLower(string value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char c)
                       { return static_cast<char>(std::tolower(c)); });

        return value;
    }

public:
    RepositoryService(uint64_t userId, uint64_t repositoryId)
        : userId(userId),
          repositoryId(repositoryId),
          git(
              repositoryId,
              Database::instance().branchRepository,
              Database::instance().commitRepository)
    {
    }

    // --- Repositorios ---

    static vector<RepositoryEntity> repositoriesOf(uint64_t userId)
    {
        return Database::instance().repositoryRepository.findByUserId(userId);
    }

    static RepositoryEntity create(
        uint64_t userId,
        const string &name,
        const string &about,
        uint64_t languageId,
        bool isPublic)
    {
        auto &repositoryRepo = Database::instance().repositoryRepository;
        vector<RepositoryEntity> userRepos = repositoryRepo.findByUserId(userId);

        for (const RepositoryEntity &repo : userRepos)
        {
            if (toLower(repo.name) == toLower(name))
            {
                throw runtime_error("Ya tienes un repositorio con ese nombre.");
            }
        }

        uint64_t nextId = repositoryRepo.count() + 1;

        RepositoryEntity newRepo;
        newRepo.userId = userId;
        newRepo.id = nextId;
        newRepo.name = name;
        newRepo.about = about;
        newRepo.languageId = languageId;
        newRepo.stars = 0;
        newRepo.forks = 0;
        newRepo.isPublic = isPublic;

        if (!repositoryRepo.create(newRepo))
        {
            throw runtime_error("No se pudo registrar el repositorio.");
        }

        // Carpeta fisica del repositorio: storage/repositories/<userId>/<repositoryId>
        fs::create_directories(fs::path(PROJECT_ROOT) / "storage" / "repositories" / std::to_string(userId) / std::to_string(nextId));

        return newRepo;
    }

    // --- Explorador de Archivos (Code) ---

    vector<Entry> entries(const vector<string> &entryNames) const
    {
        const fs::path path = buildPath(entryNames);
        vector<Entry> entries;

        if (!fs::is_directory(path))
        {
            return entries;
        }

        for (const auto &_entry : fs::directory_iterator(path))
        {
            Entry::Type type;

            if (_entry.is_directory())
            {
                type = Entry::Type::Directory;
            }
            else if (_entry.is_regular_file())
            {
                type = Entry::Type::File;
            }
            else
            {
                continue;
            }

            entries.push_back(
                {_entry.path().filename().string(),
                 type});
        }

        return entries;
    }

    Entry::Type typeOf(const vector<string> &entryNames) const
    {
        const fs::path path = buildPath(entryNames);

        if (fs::is_directory(path))
        {
            return Entry::Type::Directory;
        }
        else if (fs::is_regular_file(path))
        {
            return Entry::Type::File;
        }

        throw runtime_error("Tipo de entrada no identificado.");
    }

    void openFile(const vector<string> &entries)
    {
        const fs::path filePath = buildPath(entries);

        if (!fs::is_regular_file(filePath))
        {
            throw runtime_error("La entrada no es un archivo.");
        }

        AppContext::instance().terminal().disableMouse();

#ifdef _WIN32
        const string command = "notepad " + filePath.string();
#else
        const string command = "nano " + filePath.string();
#endif

        std::system(command.c_str());
        AppContext::instance().terminal().enableMouse();
    }

    void createDirectory(const string &name, const vector<string> &directoryNav) const
    {
        fs::create_directory(buildPath(directoryNav) / name);
    }

    void createFile(const string &name, const vector<string> &directoryNav) const
    {
        const fs::path path = buildPath(directoryNav) / name;

        ofstream file(path.string(), std::ios::app);

        if (!file)
        {
            throw runtime_error("No se pudo crear el archivo: " + path.string());
        }
    }

    // --- Control de Versiones (VCS / Git) ---

    vector<BranchEntity> branches() const
    {
        return Database::instance().branchRepository.findByRepositoryId(repositoryId);
    }

    bool changeBranchTo(const string &branchName)
    {
        return git.switchBranch(branchName);
    }

    bool createBranch(const string &name)
    {
        return git.branch(name);
    }

    Log commitsByTitle(bool ascending)
    {
        return git.commitsByTitle(ascending);
    }

    Log getLog() const
    {
        return git.log();
    }

    bool createCommit(const string &title)
    {
        return git.commit(title);
    }

    // --- Issues ---

    vector<IssueEntity> getIssues() const
    {
        return Database::instance().issueRepository.findByRepositoryId(repositoryId);
    }

    void loadIssues(function<void(const IssueEntity &)> closure) const
    {
        for (const IssueEntity &issue : Database::instance().issueRepository.findByRepositoryId(repositoryId))
        {
            closure(issue);
        }
    }

    IssueEntity createIssue(const string &title, const string &description, int priority)
    {
        auto &issueRepo = Database::instance().issueRepository;

        IssueEntity newIssue;
        newIssue.repositoryId = repositoryId;
        newIssue.id = issueRepo.count() + 1;
        newIssue.title = title;
        newIssue.description = description;
        newIssue.priority = priority;

        if (!issueRepo.create(newIssue))
        {
            throw runtime_error("No se pudo crear el issue.");
        }

        return newIssue;
    }

    // --- Pull Requests ---

    vector<PullRequestEntity> getPullRequests() const
    {
        return Database::instance().pullRequestRepository.findByRepositoryId(repositoryId);
    }

    void loadPullRequests(function<void(const PullRequestEntity &)> closure) const
    {
        for (const PullRequestEntity &pr : Database::instance().pullRequestRepository.findByRepositoryId(repositoryId))
        {
            closure(pr);
        }
    }

    PullRequestEntity createPullRequest(
        const string &title,
        const string &description,
        uint64_t sourceBranchId,
        uint64_t targetBranchId,
        int priority)
    {
        auto &pullRequestRepo = Database::instance().pullRequestRepository;

        PullRequestEntity newPr;
        newPr.repositoryId = repositoryId;
        newPr.id = pullRequestRepo.count() + 1;
        newPr.title = title;
        newPr.description = description;
        newPr.targetBranchId = targetBranchId;
        newPr.sourceBranchId = sourceBranchId;
        newPr.mergedCommitId = "";
        newPr.priority = priority;

        if (!pullRequestRepo.create(newPr))
        {
            throw runtime_error("No se pudo crear el pull request.");
        }

        return newPr;
    }

    // --- Discussions ---

    vector<DiscussionEntity> getDiscussions() const
    {
        return Database::instance().discussionRepository.findByRepositoryId(repositoryId);
    }

    DiscussionEntity createDiscussion(uint64_t authorId, const string &content, const Date &publishDate)
    {
        auto &discussionRepo = Database::instance().discussionRepository;

        DiscussionEntity newDiscussion;
        newDiscussion.repositoryId = repositoryId;
        newDiscussion.id = discussionRepo.count() + 1;
        newDiscussion.content = content;
        newDiscussion.authorId = authorId;
        newDiscussion.publishDate = publishDate;

        if (!discussionRepo.create(newDiscussion))
        {
            throw runtime_error("No se pudo crear la discusión.");
        }

        return newDiscussion;
    }
};
