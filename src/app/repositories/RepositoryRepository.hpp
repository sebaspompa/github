#pragma once

#include <string>
#include <optional>
#include <vector>
#include <functional>
#include <cstdint>
#include <algorithm>
#include <cctype>
#include <sstream>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"
#include "src/data_structures/AVLTree.hpp"
#include "src/app/repositories/TextTokenizer.hpp"

using std::function;
using std::optional;
using std::string;
using std::vector;

struct RepositoryEntity
{
    uint64_t userId;
    uint64_t id;
    string name;
    string about;
    uint64_t languageId;
    int stars;
    int forks;
    bool isPublic;
};

// schema: USER_ID - ID - NAME - ABOUT - LANGUAGE_ID - STARS - FORKS - IS_PUBLIC
struct RepositoryRepository
{
private:
    // Config
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 8;

    static constexpr int USER_ID_INDEX = 0;
    static constexpr int ID_INDEX = 1;
    static constexpr int NAME_INDEX = 2;
    static constexpr int ABOUT_INDEX = 3;
    static constexpr int LANGUAGE_ID_INDEX = 4;
    static constexpr int STARS_INDEX = 5;
    static constexpr int FORKS_INDEX = 6;
    static constexpr int IS_PUBLIC_INDEX = 7;

    const string filePath;

    // DB principal indexado por id del repositorio
    Dictionary<uint64_t, RepositoryEntity> repositoriesById;

    // Mapea: userId -> [repositoryId]
    Dictionary<uint64_t, vector<uint64_t>> userToRepoIds;

    // Mapea: palabra clave -> [repositoryId]
    Dictionary<string, vector<uint64_t>> wordToRepoIds;

    AVLTree<std::pair<string, uint64_t>, uint64_t> repositoriesByName;

private:
    static string lowerText(string text)
    {
        for (char &c : text)
        {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }

        return text;
    }

    void indexRepositoryName(const RepositoryEntity &repository)
    {
        repositoriesByName.insert({lowerText(repository.name), repository.id}, repository.id);
    }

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
                wordToRepoIds.add(word, {repository.id});
            }

        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            RepositoryEntity repository;

            repository.userId = static_cast<uint64_t>(std::stoull(row[USER_ID_INDEX]));
            repository.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            repository.name = row[NAME_INDEX];
            repository.about = row[ABOUT_INDEX];
            repository.languageId = static_cast<uint64_t>(std::stoull(row[LANGUAGE_ID_INDEX]));
            repository.stars = std::stoi(row[STARS_INDEX]);
            repository.forks = std::stoi(row[FORKS_INDEX]);
            repository.isPublic = row[IS_PUBLIC_INDEX] == "1";

            repositoriesById.add(repository.id, repository);

            indexUserRepository(repository.userId, repository.id);

            indexRepositoryKeywords(repository);

            indexRepositoryName(repository);
        });
    }

    void persist(const RepositoryEntity &repository) const
    {
        const string id = std::to_string(repository.id);

        FileStorage::upsert(filePath, FIELD_COUNT, DELIMITER,
        {
            std::to_string(repository.userId),
            id,
            repository.name,
            repository.about,
            std::to_string(repository.languageId),
            std::to_string(repository.stars),
            std::to_string(repository.forks),
            repository.isPublic ? "1" : "0"
        },
        [&id](const auto &row) -> bool
        {
            return id == row[ID_INDEX];
        });
    }

public:
    RepositoryRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    bool create(const RepositoryEntity &repository)
    {
        if (repositoriesById.contains(repository.id))
        {
            return false;
        }

        persist(repository);
        repositoriesById.add(repository.id, repository);
        indexUserRepository(repository.userId, repository.id);
        indexRepositoryKeywords(repository);
        indexRepositoryName(repository);

        return true;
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

    size_t count() const
    {
        return repositoriesById.count();
    }

    vector<RepositoryEntity> findByNamePrefix(const string &prefix) const
    {
        vector<RepositoryEntity> result;
        const string wanted = lowerText(prefix);

        repositoriesByName.forEachInRange(
            [&wanted](const std::pair<string, uint64_t> &key)
            {
                const int order = key.first.compare(0, wanted.size(), wanted);
                return order < 0 ? -1 : (order > 0 ? 1 : 0);
            },
            [this, &result](const std::pair<string, uint64_t> &, uint64_t id)
            {
                if (auto repository = repositoriesById.get(id))
                {
                    result.push_back(*repository);
                }
            });

        return result;
    }

    vector<RepositoryEntity> search(const string &query) const
    {
        stringstream stream(lowerText(query));
        vector<string> terms;
        string term;
        string fullQuery;

        while (stream >> term)
        {
            fullQuery += (fullQuery.empty() ? "" : " ") + term;
            terms.push_back(term);
        }

        if (terms.empty())
        {
            return {};
        }

        vector<RepositoryEntity> result = findByNamePrefix(fullQuery);

        vector<RepositoryEntity> groups[2];

        for (const auto &entry : repositoriesById)
        {
            const string name = lowerText(entry.value.name);

            if (name.starts_with(fullQuery))
            {
                continue;
            }

            const string text = name + " " + lowerText(entry.value.about);

            bool matches = true;
            bool inName = true;

            for (const string &word : terms)
            {
                matches = matches && text.find(word) != string::npos;
                inName = inName && name.find(word) != string::npos;
            }

            if (matches)
            {
                groups[inName ? 0 : 1].push_back(entry.value);
            }
        }

        for (auto &group : groups)
        {
            std::sort(group.begin(), group.end(),
                      [](const RepositoryEntity &a, const RepositoryEntity &b)
                      { return a.id < b.id; });

            result.insert(result.end(), group.begin(), group.end());
        }

        return result;
    }

    void visitAll(function<void(const RepositoryEntity &)> onEachVisit) const
    {
        for (const auto &entry : repositoriesById)
        {
            onEachVisit(entry.value);
        }
    }
};
