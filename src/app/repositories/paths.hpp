#pragma once

#include <filesystem>

namespace fs = std::filesystem;

namespace Paths
{
    // `inline` permite definir la misma variable en múltiples unidades de traducción `.cpp`, manteniendo una única entidad en el programa

    inline const fs::path root = PROJECT_ROOT;

    namespace Storage
    {
        inline const fs::path path = Paths::root / "storage";
        // inline const fs::path repositories = path / "repositories";

        namespace System
        {
            inline const fs::path path = Storage::path / "system";

            inline const fs::path branches = path / "branches.txt";
            inline const fs::path commits = path / "commits.txt";
            inline const fs::path comments = path / "comments.txt";
            inline const fs::path discussions = path / "discussions.txt";
            inline const fs::path issueLabels = path / "issue_labels.txt";
            inline const fs::path issues = path / "issues.txt";
            inline const fs::path labels = path / "labels.txt";
            inline const fs::path milestones = path / "milestones.txt";
            inline const fs::path news = path / "news.txt";
            inline const fs::path organizationMemberships = path / "organization_memberships.txt";
            inline const fs::path organizations = path / "organizations.txt";
            inline const fs::path pullRequestLabels = path / "pull_request_labels.txt";
            inline const fs::path pullRequests = path / "pull_requests.txt";
            inline const fs::path releases = path / "releases.txt";
            inline const fs::path repositories = path / "repositories.txt";
            inline const fs::path reviews = path / "reviews.txt";
            inline const fs::path tags = path / "tags.txt";
            inline const fs::path users = path / "users.txt";
        }
    }
}