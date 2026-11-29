#pragma once

#include <string>
#include <optional>

#include "src/app/repositories/Database.hpp"


struct RepositoryViewModel
{
private:
    RepositoryRepository &repositoryRepository = Database::instance().repositoryRepository;
    UserRepository &userRepository = Database::instance().userRepository;
    OrganizationRepository &organizationRepository = Database::instance().organizationRepository;

    optional<RepositoryEntity> repository;
    optional<UserEntity> owner;
    optional<OrganizationEntity> organization;

    const string LANGUAGE = "C++";

public:
    RepositoryViewModel(uint64_t repositoryId)
    {
        repository = repositoryRepository.findById(repositoryId);

        if (repository.has_value())
        {
            if (repository->userId != 0)
            {
                owner = userRepository.findById(repository->userId);
            }
            else if (repository->organizationId != 0)
            {
                organization = organizationRepository.findById(repository->organizationId);
            }
        }
    }

    bool hasRepository() const
    {
        return repository.has_value();
    }

    bool hasOwner() const
    {
        return owner.has_value();
    }

    bool hasOrganization() const
    {
        return organization.has_value();
    }

    const RepositoryEntity &getRepository() const
    {
        return repository.value();
    }

    const UserEntity &getOwner() const
    {
        return owner.value();
    }

    const OrganizationEntity &getOrganization() const
    {
        return organization.value();
    }

    const string &getLanguage() const
    {
        return LANGUAGE;
    }

    string getCreationDate() const
    {
        const Date &date = repository->creationDate;

        return std::to_string(date.day) + "/" +
               std::to_string(date.month) + "/" +
               std::to_string(date.year);
    }

    string getVisibility() const
    {
        return repository->isPublic ? "Public" : "Private";
    }
};
