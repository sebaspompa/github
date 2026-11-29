#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"

using std::string;
using std::vector;

enum class OrganizationRole
{
    Owner, // 0
    Admin, // 1
    Member // 2
};

struct OrganizationMembershipEntity
{
    uint64_t organizationId;
    uint64_t userId;
    OrganizationRole role;
};

// schema: ORGANIZATION_ID - USER_ID - ROLE
struct OrganizationMembershipRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 3;

    static constexpr int ORGANIZATION_ID_INDEX = 0;
    static constexpr int USER_ID_INDEX = 1;
    static constexpr int ROLE_INDEX = 2;

    const string filePath;

    Dictionary<uint64_t, vector<OrganizationMembershipEntity>> organizationToMemberships;
    Dictionary<uint64_t, vector<OrganizationMembershipEntity>> userToMemberships;

    size_t membershipCount = 0;

    void indexMembership(const OrganizationMembershipEntity &membership)
    {
        if (organizationToMemberships.contains(membership.organizationId))
        {
            organizationToMemberships[membership.organizationId].push_back(membership);
        }
        else
        {
            organizationToMemberships.add(membership.organizationId, { membership });
        }

        if (userToMemberships.contains(membership.userId))
        {
            userToMemberships[membership.userId].push_back(membership);
        }
        else
        {
            userToMemberships.add(membership.userId, { membership });
        }
    }

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            OrganizationMembershipEntity membership;

            membership.organizationId = static_cast<uint64_t>(std::stoull(row[ORGANIZATION_ID_INDEX]));
            membership.userId = static_cast<uint64_t>(std::stoull(row[USER_ID_INDEX]));
            membership.role = static_cast<OrganizationRole>(std::stoi(row[ROLE_INDEX]));

            indexMembership(membership);

            membershipCount++;
        });
    }

public:
    OrganizationMembershipRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    vector<OrganizationMembershipEntity> findByOrganizationId(uint64_t organizationId) const
    {
        auto memberships = organizationToMemberships.get(organizationId);

        if (!memberships)
        {
            return {};
        }

        return *memberships;
    }

    vector<OrganizationMembershipEntity> findByUserId(uint64_t userId) const
    {
        auto memberships = userToMemberships.get(userId);

        if (!memberships)
        {
            return {};
        }

        return *memberships;
    }

    size_t count() const
    {
        return membershipCount;
    }
};