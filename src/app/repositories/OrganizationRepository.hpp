#pragma once

#include <string>
#include <optional>
#include <cstdint>

#include "src/app/repositories/FileStorage.hpp"
#include "src/data_structures/Dictionary.hpp"

using std::optional;
using std::string;

struct OrganizationEntity
{
    uint64_t id;
    string name;
    string description;
    string location;
};

// schema: ID - NAME - DESCRIPTION - LOCATION
struct OrganizationRepository
{
private:
    static constexpr char DELIMITER = '|';
    static constexpr int FIELD_COUNT = 4;

    static constexpr int ID_INDEX = 0;
    static constexpr int NAME_INDEX = 1;
    static constexpr int DESCRIPTION_INDEX = 2;
    static constexpr int LOCATION_INDEX = 3;

    const string filePath;

    // DB principal indexado por id de la organizacion
    Dictionary<uint64_t, OrganizationEntity> organizationsById;

    // Mapea: name -> id
    Dictionary<string, uint64_t> nameToOrgId;

    void load()
    {
        FileStorage::forEach(filePath, FIELD_COUNT, DELIMITER, [this](const auto &row)
        {
            OrganizationEntity organization;

            organization.id = static_cast<uint64_t>(std::stoull(row[ID_INDEX]));
            organization.name = row[NAME_INDEX];
            organization.description = row[DESCRIPTION_INDEX];
            organization.location = row[LOCATION_INDEX];

            organizationsById.add(organization.id, organization);

            nameToOrgId.add(organization.name, organization.id);
        });
    }

public:
    OrganizationRepository(const string &filePath) : filePath(filePath)
    {
        load();
    }

    optional<OrganizationEntity> findById(uint64_t id) const
    {
        return organizationsById.get(id);
    }

    optional<OrganizationEntity> findByName(const string &name) const
    {
        const auto id = nameToOrgId.get(name);

        return id ? organizationsById.get(*id) : std::nullopt;
    }

    size_t count() const
    {
        return organizationsById.count();
    }
};