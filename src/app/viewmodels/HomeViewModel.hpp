#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <optional>

#include "src/app/repositories/Database.hpp"
#include "src/sort_algs/HeapSort.hpp"

using std::string;
using std::vector;
using std::uint64_t;
using std::optional;

enum class RepositoryVisibility
{
    All,
    Public,
    Private
};

enum class RepositorySort
{
    Stars,
    Forks,
    CreationDate
};

struct HomeViewModel
{
private:
    RepositoryRepository &repositoryRepository = Database::instance().repositoryRepository;
    UserRepository &userRepository = Database::instance().userRepository;

    string searchQuery;
    string userSearchQuery;

    RepositoryVisibility visibilityFilter = RepositoryVisibility::All;

    int minStars = 0;
    int minForks = 0;

    RepositorySort sortOrder = RepositorySort::Stars;

    optional<UserEntity> selectedUser;

    vector<UserEntity> userSuggestions;

    vector<RepositoryEntity> searchResults;
    vector<RepositoryEntity> repositories;

    uint64_t version = 0;

private:
    bool matchesFilters(const RepositoryEntity& repository) const
    {
        if (visibilityFilter == RepositoryVisibility::Public && !repository.isPublic)
        {
            return false;
        }

        if (visibilityFilter == RepositoryVisibility::Private && repository.isPublic)
        {
            return false;
        }

        if (repository.stars < minStars)
        {
            return false;
        }

        if (repository.forks < minForks)
        {
            return false;
        }

        return true;
    }

    bool isNewerDate(const Date& a, const Date& b) const
    {
        if (a.year != b.year)
        {
            return a.year > b.year;
        }

        if (a.month != b.month)
        {
            return a.month > b.month;
        }

        return a.day > b.day;
    }

    void applyFilters()
    {
        repositories.clear();

        for (const RepositoryEntity& repository : searchResults)
        {
            if (matchesFilters(repository))
            {
                repositories.push_back(repository);
            }
        }

        applySorting();

        version++;
    }

    void applySorting()
    {
         if (sortOrder == RepositorySort::Stars && searchQuery.empty())
        {
            return;
        }

        switch (sortOrder)
        {
            case RepositorySort::Stars:
                HeapSort::sortAscending(repositories, [](const RepositoryEntity& a, const RepositoryEntity& b)
                {
                    return a.stars > b.stars;
                });
                break;

            case RepositorySort::Forks:
                HeapSort::sortAscending(repositories, [](const RepositoryEntity& a, const RepositoryEntity& b)
                {
                    return a.forks > b.forks;
                });
                break;

            case RepositorySort::CreationDate:
                HeapSort::sortAscending(repositories, [this](const RepositoryEntity& a, const RepositoryEntity& b)
                {
                    return isNewerDate(a.creationDate, b.creationDate);
                });
                break;
        }
    }

public:
    HomeViewModel()
    {
        refresh();
    }

    void setSearchQuery(const string& query)
    {
        if (searchQuery == query)
        {
            return;
        }

        searchQuery = query;
        refresh();
    }

    void setUserSearchQuery(const string& query)
    {
        if (userSearchQuery == query)
        {
            return;
        }

        userSearchQuery = query;
        userSuggestions = searchUsersByPrefix(query);
    }

    void selectUser(const UserEntity& user)
    {
        selectedUser = user;

        userSearchQuery.clear();
        userSuggestions.clear();

        refresh();
    }

    void clearSelectedUser()
    {
        if (!selectedUser)
        {
            return;
        }

        selectedUser.reset();

        refresh();
    }

    void setVisibilityFilter(RepositoryVisibility visibility)
    {
        if (visibilityFilter == visibility)
        {
            return;
        }

        visibilityFilter = visibility;
        applyFilters();
    }

    void setMinStars(int stars)
    {
        if (stars < 0)
        {
            stars = 0;
        }

        if (minStars == stars)
        {
            return;
        }

        minStars = stars;
        applyFilters();
    }

    void setMinForks(int forks)
    {
        if (forks < 0)
        {
            forks = 0;
        }

        if (minForks == forks)
        {
            return;
        }

        minForks = forks;
        applyFilters();
    }

    void setSortOrder(RepositorySort order)
    {
        if (sortOrder == order)
        {
            return;
        }

        sortOrder = order;
        applyFilters();
    }

    void refresh()
    {
        if (searchQuery.empty())
        {
            searchResults = selectedUser
                ? repositoryRepository.getOrderedByStarsForUser(selectedUser->id)
                : repositoryRepository.getOrderedByStars();

            applyFilters();
            return;
        }

        if (selectedUser)
        {
            searchResults = repositoryRepository.findByUserId(selectedUser->id);

            if (!searchQuery.empty())
            {
                const vector<RepositoryEntity> matchingRepositories = repositoryRepository.search(searchQuery);

                searchResults.erase(
                    std::remove_if(searchResults.begin(), searchResults.end(), [&matchingRepositories](const RepositoryEntity& repository)
                    {
                        return std::none_of(matchingRepositories.begin(), matchingRepositories.end(), [&repository](const RepositoryEntity& match)
                        {
                            return match.id == repository.id;
                        });
                    }),
                    searchResults.end()
                );
            }
        }
        else
        {
            searchResults = searchQuery.empty() ? repositoryRepository.findAll(5) : repositoryRepository.search(searchQuery);
        }

        applyFilters();
    }

    optional<RepositoryEntity> addStar(uint64_t repositoryId)
    {
        optional<RepositoryEntity> updated = repositoryRepository.addStar(repositoryId);

        if (updated)
        {
            refresh();
        }

        return updated;
    }

    optional<RepositoryEntity> removeStar(uint64_t repositoryId)
    {
        optional<RepositoryEntity> updated = repositoryRepository.removeStar(repositoryId);

        if (updated)
        {
            refresh();
        }

        return updated;
    }

    void clearFilters()
    {
        searchQuery.clear();
        userSearchQuery.clear();
        userSuggestions.clear();

        selectedUser.reset();

        visibilityFilter = RepositoryVisibility::All;
        minStars = 0;
        minForks = 0;
        sortOrder = RepositorySort::Stars;

        refresh();
    }

    vector<UserEntity> searchUsersByPrefix(const string& prefix) const
    {
        if (prefix.empty())
        {
            return {};
        }

        vector<UserEntity> suggestions = userRepository.findByUsernamePrefix(prefix, 5);

        return suggestions;
    }

    const vector<RepositoryEntity>& getRepositories() const
    {
        return repositories;
    }

    const vector<UserEntity>& getUserSuggestions() const
    {
        return userSuggestions;
    }

    const optional<UserEntity>& getSelectedUser() const
    {
        return selectedUser;
    }

    const string& getSearchQuery() const
    {
        return searchQuery;
    }

    const string& getUserSearchQuery() const
    {
        return userSearchQuery;
    }

    RepositoryVisibility getVisibilityFilter() const
    {
        return visibilityFilter;
    }

    int getMinStars() const
    {
        return minStars;
    }

    int getMinForks() const
    {
        return minForks;
    }

    RepositorySort getSortOrder() const
    {
        return sortOrder;
    }

    size_t getResultCount() const
    {
        return repositories.size();
    }

    uint64_t getVersion() const
    {
        return version;
    }

    bool isSearching() const
    {
        return !searchQuery.empty();
    }

    bool hasSelectedUser() const
    {
        return selectedUser.has_value();
    }

    bool hasUserSuggestions() const
    {
        return !userSuggestions.empty();
    }

    bool hasActiveFilters() const
    {
        return visibilityFilter != RepositoryVisibility::All || minStars > 0 || minForks > 0 || selectedUser.has_value() || !searchQuery.empty();
    }

    bool hasResults() const
    {
        return !repositories.empty();
    }
};