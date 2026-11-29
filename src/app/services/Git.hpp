#pragma once

#include <string>
#include <vector>
#include <optional>
#include <stdexcept>
#include <cstdint>

#include "src/app/repositories/BranchRepository.hpp"
#include "src/app/repositories/CommitRepository.hpp"

// Data Structures
#include "src/data_structures/LinkedList.hpp"
#include "src/data_structures/DoublyLinkedList.hpp"

using std::optional;
using std::runtime_error;
using std::string;
using std::vector;

using Log = vector<CommitEntity>;

struct Git
{
private:
    uint64_t repositoryId;

    BranchRepository &branchRepo;
    CommitRepository &commitRepo;

    LinkedList<BranchEntity> branches;
    uint64_t currentBranchId;

    DoublyLinkedList<CommitEntity> commits;

    bool commitsSorted = false;

private:
    BranchEntity currentBranch() const
    {
        BranchEntity b;
        bool found = false;

        branches.forEach(
            [this, &b, &found](const BranchEntity &branch)
            {
                if (branch.id == currentBranchId)
                {
                    b = branch;
                    found = true;
                }
            });

        if (found)
        {
            return b;
        }

        throw runtime_error("No se encontró la rama actual.");
    }

    BranchEntity branchOf(const string &branchName) const
    {
        BranchEntity b;
        bool found = false;

        branches.forEach(
            [&b, &found, &branchName](const BranchEntity &branch)
            {
                if (branch.name == branchName)
                {
                    b = branch;
                    found = true;
                }
            });

        if (found)
        {
            return b;
        }

        throw runtime_error("La rama no existe.");
    }

    bool branchExists(const string &name) const
    {
        bool found = false;

        branches.forEach(
            [&name, &found](const BranchEntity &branch)
            {
                if (branch.name == name)
                {
                    found = true;
                }
            });

        return found;
    }

    void updateCurrentBranch(const string &commitId)
    {
        branches.map(
            [this, &commitId](BranchEntity &branch)
            {
                if (branch.id == currentBranchId)
                {
                    branch.commitId = commitId;
                    branchRepo.update(branch);
                }
            });
    }

    void loadBranches()
    {
        vector<BranchEntity> repoBranches = branchRepo.findByRepositoryId(repositoryId);

        for (const BranchEntity &branch : repoBranches)
        {
            branches.append(branch);

            if (branch.name == "main")
            {
                currentBranchId = branch.id;
            }
        }

        if (!repoBranches.empty() && currentBranchId == 0)
        {
            currentBranchId = repoBranches.front().id;
        }
    }

    void loadCommits()
    {
        vector<CommitEntity> repoCommits = commitRepo.findByRepositoryId(repositoryId);

        for (const CommitEntity &commit : repoCommits)
        {
            commits.append(commit);
        }
    }

    void createDefaultBranch()
    {
        if (!branches.isEmpty())
        {
            return;
        }

        BranchEntity defaultBranch;
        defaultBranch.repositoryId = repositoryId;
        defaultBranch.id = branchRepo.count() + 1;
        defaultBranch.name = "main";
        defaultBranch.commitId = "";

        if (branchRepo.create(defaultBranch))
        {
            currentBranchId = defaultBranch.id;
            branches.append(defaultBranch);
        }
    }

public:
    Git(uint64_t repositoryId, BranchRepository &branchRepo, CommitRepository &commitRepo)
        : repositoryId(repositoryId), branchRepo(branchRepo), commitRepo(commitRepo), currentBranchId(0)
    {
        loadBranches();
        loadCommits();
        createDefaultBranch();
    }

    bool commit(const string &title)
    {
        if (title.empty())
        {
            return false;
        }

        BranchEntity current = currentBranch();

        CommitEntity newCommit;
        newCommit.repositoryId = repositoryId;
        newCommit.id = std::to_string(commitRepo.count() + 1);
        newCommit.title = title;
        newCommit.parentCommitId = current.commitId;

        if (!commitRepo.create(newCommit))
        {
            return false;
        }

        commits.append(newCommit);
        commitsSorted = false;
        updateCurrentBranch(newCommit.id);

        return true;
    }

    // Crea una rama a partir de la rama actual
    bool branch(const string &name)
    {
        if (name.empty() || branches.isEmpty() || branchExists(name))
        {
            return false;
        }

        BranchEntity current = currentBranch();

        BranchEntity newBranch;
        newBranch.repositoryId = repositoryId;
        newBranch.id = branchRepo.count() + 1;
        newBranch.name = name;
        newBranch.commitId = current.commitId;

        if (!branchRepo.create(newBranch))
        {
            return false;
        }

        branches.append(newBranch);

        return true;
    }

    // Cambia la rama actual a la rama especificada
    bool switchBranch(const string &name)
    {
        try
        {
            BranchEntity target = branchOf(name);
            currentBranchId = target.id;
            return true;
        }
        catch (const std::exception &)
        {
            return false;
        }
    }

    Log commitsByTitle(bool ascending)
    {
        if (!commitsSorted)
        {
            commits.mergeSort([](const CommitEntity &a, const CommitEntity &b) { return a.title > b.title; });
            commitsSorted = true;
        }

        Log result;
        const auto collect = [&result](CommitEntity &commit) { result.push_back(commit); };

        if (ascending)
        {
            commits.forEach(collect);
        }
        else
        {
            commits.forEachFromLast(collect);
        }

        return result;
    }

    // Recorre el historial de commits desde el HEAD de la rama actual hacia atrás
    Log log() const
    {
        Log history;
        BranchEntity current = currentBranch();
        string cursor = current.commitId;

        while (!cursor.empty())
        {
            auto commitOpt = commitRepo.findById(cursor);

            if (!commitOpt)
            {
                break;
            }

            history.push_back(*commitOpt);
            cursor = commitOpt->parentCommitId;
        }

        return history;
    }
};
