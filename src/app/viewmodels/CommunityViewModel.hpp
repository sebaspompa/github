#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "src/app/services/CollaborationService.hpp"
#include "src/app/services/SessionService.hpp"

class CommunityViewModel
{
private:
    CollaborationService collaboration;

    uint64_t userId = 0;
    std::string query;

    std::vector<std::string> repositories;
    std::vector<std::string> direct;
    std::vector<std::string> indirect;

    static std::string username(uint64_t id)
    {
        const auto account = Database::instance().accountRepository.findById(id);
        return account ? account->username : "usuario " + std::to_string(id);
    }

    void load()
    {
        repositories.clear();
        direct.clear();
        indirect.clear();

        for (uint64_t id : collaboration.repositoriesOf(userId))
        {
            const auto repository = Database::instance().repositoryRepository.findById(id);

            if (repository)
            {
                repositories.push_back(repository->name);
            }
        }

        for (const RelatedUser &user : collaboration.relatedUsers(userId))
        {
            if (user.level == 1)
            {
                direct.push_back(username(user.id));
            }
            else
            {
                indirect.push_back(username(user.id) + " (nivel " + std::to_string(user.level) + ")");
            }
        }
    }

public:
    CommunityViewModel()
    {
        userId = SessionService::instance().session();
        load();
    }

    void setQuery(const std::string &value)
    {
        if (query == value)
        {
            return;
        }

        query = value;

        if (query.empty())
        {
            userId = SessionService::instance().session();
        }
        else if (query.find_first_not_of("0123456789") == std::string::npos)
        {
            userId = std::stoull(query);
        }
        else
        {
            userId = 0;
        }

        load();
    }

    uint64_t getUserId() const
    {
        return userId;
    }

    std::string getUsername() const
    {
        return Database::instance().accountRepository.findById(userId) ? username(userId) : "no encontrado";
    }

    const std::vector<std::string> &getRepositories() const
    {
        return repositories;
    }

    const std::vector<std::string> &getDirectCollaborators() const
    {
        return direct;
    }

    const std::vector<std::string> &getIndirectCollaborators() const
    {
        return indirect;
    }

    const std::vector<Community> &getCommunities() const
    {
        return collaboration.communities();
    }

    std::size_t getCommunityNumber() const
    {
        return collaboration.communityNumberOf(userId);
    }
};
