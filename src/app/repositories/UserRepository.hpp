#pragma once

#include <string>
#include <optional>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"
#include "src/data_structures/BST.hpp"
#include "src/app/models/Date.hpp"

using std::optional;
using std::string;


struct BSTUser
{
    uint64_t id;
    string username;

    bool operator<(const BSTUser &other) const
    {
        return username < other.username;
    }

    bool operator>(const BSTUser &other) const
    {
        return username > other.username;
    }
};

struct UserEntity
{
    uint64_t id;
    string username;
    string name;
    string bio;
    string location;
    Date joinDate;
};

// schema: ID - USERNAME - NAME - BIO - LOCATION - DD - MM - YYYY
struct UserRepository
{
private:
    // Config
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 8;

    static constexpr int ID_INDEX = 0;
    static constexpr int USERNAME_INDEX = 1;
    static constexpr int NAME_INDEX = 2;
    static constexpr int BIO_INDEX = 3;
    static constexpr int LOCATION_INDEX = 4;
    static constexpr int DAY_INDEX = 5;
    static constexpr int MONTH_INDEX = 6;
    static constexpr int YEAR_INDEX = 7;

    const string filePath;

    // DB principal indexado por id del usuario
    Dictionary<uint64_t, UserEntity> usersById;

    // Mapea: username -> id
    Dictionary<string, uint64_t> usernameToUserId;

    // Arbol para el autocompletado por nombre de usuario
    BinarySearchTree<BSTUser> bst;

private:
    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            UserEntity user;

            user.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            user.username = row[USERNAME_INDEX];
            user.name = row[NAME_INDEX];
            user.bio = row[BIO_INDEX];
            user.location = row[LOCATION_INDEX];
            user.joinDate.day = std::stoi(row[DAY_INDEX]);
            user.joinDate.month = std::stoi(row[MONTH_INDEX]);
            user.joinDate.year = std::stoi(row[YEAR_INDEX]);

            usersById.add(user.id, user);

            usernameToUserId.add(user.username, user.id);

            bst.insert({ user.id, user.username });
        });
    }

public:
    UserRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<UserEntity> findById(uint64_t id) const
    {
        return usersById.get(id);
    }

    optional<UserEntity> findByUsername(const string &username) const
    {
        const auto id = usernameToUserId.get(username);

        return id ? usersById.get(*id) : std::nullopt;
    }

    vector<UserEntity> findByUsernamePrefix(const string &prefix, int n) const
    {
        vector<BSTUser> result = bst.filter(
            [&prefix](const auto &u) { return u.username.starts_with(prefix); },
            [&prefix](const auto &u) { return prefix < u.username; },
            n
        );

        vector<UserEntity> users;
        users.reserve(result.size());

        for (const auto &u : result)
        {
            if (auto ue = usersById.get(u.id))
            {
                users.push_back(*ue);
            }
        }

        return users;
    }

    size_t count() const
    {
        return usersById.count();
    }
};