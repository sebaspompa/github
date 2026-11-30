#pragma once

#include <string>
#include <optional>
#include <vector>
#include <unordered_set>
#include <cstdint>
#include <cctype>
#include <utility>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"
#include "src/app/repositories/TextTokenizer.hpp"
#include "src/app/models/Date.hpp"
#include "src/data_structures/AVLTree.hpp"

using std::optional;
using std::string;
using std::unordered_set;
using std::vector;

struct RepositoryEntity
{
    uint64_t userId;
    uint64_t organizationId;
    uint64_t id;
    string name;
    string about;
    uint64_t languageId;
    int stars;
    int forks;
    bool isPublic;
    Date creationDate;
};

// schema: USER_ID - ORGANIZATION_ID - ID - NAME - ABOUT - LANGUAGE_ID - STARS - FORKS - IS_PUBLIC - DD - MM - YYYY
struct RepositoryRepository
{
private:
    // Config
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 12;

    static constexpr int USER_ID_INDEX = 0;
    static constexpr int ORGANIZATION_ID_INDEX = 1;
    static constexpr int ID_INDEX = 2;
    static constexpr int NAME_INDEX = 3;
    static constexpr int ABOUT_INDEX = 4;
    static constexpr int LANGUAGE_ID_INDEX = 5;
    static constexpr int STARS_INDEX = 6;
    static constexpr int FORKS_INDEX = 7;
    static constexpr int IS_PUBLIC_INDEX = 8;
    static constexpr int DAY_INDEX = 9;
    static constexpr int MONTH_INDEX = 10;
    static constexpr int YEAR_INDEX = 11;

    const string filePath;

    // DB principal indexado por id del repositorio
    Dictionary<uint64_t, RepositoryEntity> repositoriesById;

    // Mapea: userId -> [repositoryId]
    Dictionary<uint64_t, vector<uint64_t>> userToRepoIds;

    // Mapea: palabra clave -> [repositoryId]
    Dictionary<string, vector<uint64_t>> wordToRepoIds;

    // Mapea: organizationId -> [repositoryId]
    Dictionary<uint64_t, vector<uint64_t>> organizationToRepoIds;

    AVLTree<std::pair<string, uint64_t>, uint64_t> repositoriesByName;

private:
    void indexUserRepository(uint64_t userId, uint64_t repoId)
    {
        if (userToRepoIds.contains(userId))
        {
            userToRepoIds[userId].push_back(repoId);
        }
        else
        {
            userToRepoIds.add(userId, { repoId });
        }
    }

    void indexRepositoryKeywords(const RepositoryEntity &repository)
    {
        vector<string> keywords = TextTokenizer::extractKeywords(repository.name + " " + repository.about);

        for (const string &word : keywords)
        {
            if (wordToRepoIds.contains(word))
            {
                wordToRepoIds[word].push_back(repository.id);
            }
            else
            {
                wordToRepoIds.add(word, { repository.id });
            }

        }
    }

    void indexOrganizationRepository(uint64_t orgId, uint64_t repoId)
    {
        if (organizationToRepoIds.contains(orgId))
        {
            organizationToRepoIds[orgId].push_back(repoId);
        }
        else
        {
            organizationToRepoIds.add(orgId, { repoId });
        }
    }

    static string toLower(string text)
    {
        for (char &c : text)
        {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }

        return text;
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            RepositoryEntity repository;

            repository.userId = static_cast<uint64_t>(std::stoull(row[USER_ID_INDEX]));
            repository.organizationId = static_cast<uint64_t>(std::stoull(row[ORGANIZATION_ID_INDEX]));
            repository.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            repository.name = row[NAME_INDEX];
            repository.about = row[ABOUT_INDEX];
            repository.languageId = static_cast<uint64_t>(std::stoull(row[LANGUAGE_ID_INDEX]));
            repository.stars = std::stoi(row[STARS_INDEX]);
            repository.forks = std::stoi(row[FORKS_INDEX]);
            repository.isPublic = row[IS_PUBLIC_INDEX] == "1";
            repository.creationDate.day = std::stoi(row[DAY_INDEX]);
            repository.creationDate.month = std::stoi(row[MONTH_INDEX]);
            repository.creationDate.year = std::stoi(row[YEAR_INDEX]);

            repositoriesById.add(repository.id, repository);

            indexUserRepository(repository.userId, repository.id);

            indexRepositoryKeywords(repository);

            indexOrganizationRepository(repository.organizationId, repository.id);

            repositoriesByName.insert({ toLower(repository.name), repository.id }, repository.id);
        });
    }

public:
    RepositoryRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    vector<RepositoryEntity> findAll(uint64_t n) const
    {
        vector<RepositoryEntity> result;
        result.reserve(n);

        auto counter = 0;

        for (const auto &e : repositoriesById)
        {
            if (counter >= n)
            {
                break;
            }
            
            result.push_back(e.value);

            counter++;
        }

        return result;
    }

    optional<RepositoryEntity> findById(uint64_t id) const
    {
        return repositoriesById.get(id);
    }

    vector<RepositoryEntity> findByUserId(uint64_t userId) const
    {
        vector<RepositoryEntity> result;
        auto repoIds = userToRepoIds.get(userId);

        if (!repoIds)
        {
            return result;
        }

        for (uint64_t repoId : *repoIds)
        {
            auto repo = repositoriesById.get(repoId);

            if (repo)
            {
                result.push_back(*repo);
            }
        }

        return result;
    }

    vector<RepositoryEntity> findByOrganizationId(uint64_t orgId) const
    {
        vector<RepositoryEntity> result;
        auto repoIds = organizationToRepoIds.get(orgId);

        if (!repoIds)
        {
            return result;
        }

        for (uint64_t repoId : *repoIds)
        {
            auto repo = repositoriesById.get(repoId);

            if (repo)
            {
                result.push_back(*repo);
            }
        }

        return result;
    }

    size_t count() const
    {
        return repositoriesById.count();
    }

    vector<RepositoryEntity> findByNamePrefix(const string &prefix) const
    {
        vector<RepositoryEntity> result;

        if (prefix.empty())
        {
            return result;
        }

        const string wanted = toLower(prefix);

        repositoriesByName.forEachInRange(
            [&wanted](const std::pair<string, uint64_t> &key)
            {
                return key.first.compare(0, wanted.size(), wanted);
            },
            [this, &result](const std::pair<string, uint64_t> &, uint64_t repoId)
            {
                auto repo = repositoriesById.get(repoId);

                if (repo)
                {
                    result.push_back(*repo);
                }
            });

        return result;
    }

    vector<RepositoryEntity> search(const string &query) const
    {
        vector<RepositoryEntity> result;
        unordered_set<uint64_t> matchedIds;

        for (const RepositoryEntity &repository : findByNamePrefix(query))
        {
            matchedIds.insert(repository.id);
            result.push_back(repository);
        }

        vector<string> keywords = TextTokenizer::extractKeywords(query);

        for (const string &word : keywords)
        {
            auto repoIds = wordToRepoIds.get(word);

            if (!repoIds)
            {
                continue;
            }

            for (uint64_t repoId : *repoIds)
            {
                if (matchedIds.insert(repoId).second)
                {
                    auto repo = repositoriesById.get(repoId);

                    if (repo)
                    {
                        result.push_back(*repo);
                    }
                }
            }
        }

        return result;
    }
};
