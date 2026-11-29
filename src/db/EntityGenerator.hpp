#pragma once

#include <cstddef>
#include <string>

#include "MockDatabase.hpp"


struct EntityGenerator
{
    MockDatabase generate() const
    {
        MockDatabase db;

        // 1. USERS

        db.users.push_back({ 1, "carlos_01", "Carlos Quispe", "Software developer.", "Lima", { 10, 1, 2024 } });
        db.users.push_back({ 2, "ana_02", "Ana Garcia", "Frontend developer.", "Arequipa", { 15, 2, 2024 } });
        db.users.push_back({ 3, "mateo_03", "Mateo Rodriguez", "Backend developer.", "Cusco", { 20, 3, 2024 } });
        db.users.push_back({ 4, "sofia_04", "Sofia Fernandez", "Computer science student.", "Lima", { 5, 4, 2024 } });
        db.users.push_back({ 5, "diego_05", "Diego Lopez", "Open source contributor.", "Trujillo", { 12, 5, 2024 } });
        db.users.push_back({ 6, "valeria_06", "Valeria Martinez", "Software engineer.", "Piura", { 18, 6, 2024 } });
        db.users.push_back({ 7, "lucas_07", "Lucas Perez", "Full stack developer.", "Lima", { 22, 7, 2024 } });
        db.users.push_back({ 8, "camila_08", "Camila Gomez", "Mobile developer.", "Ica", { 8, 8, 2024 } });
        db.users.push_back({ 9, "javier_09", "Javier Sanchez", "Database administrator.", "Cusco", { 14, 9, 2024 } });
        db.users.push_back({ 10, "elena_10", "Elena Diaz", "UI developer.", "Chiclayo", { 25, 10, 2024 } });

        // 2. ORGANIZATIONS

        db.organizations.push_back({
            1, "OpenTech", "Open source development organization.", "Lima"
        });

        db.organizations.push_back({
            2, "CodeLab", "Software engineering organization.", "Arequipa"
        });

        // 3. ORGANIZATION MEMBERSHIPS

        db.organizationMemberships.push_back({ 1, 1, OrganizationRole::Owner });
        db.organizationMemberships.push_back({ 1, 2, OrganizationRole::Admin });
        db.organizationMemberships.push_back({ 1, 3, OrganizationRole::Member });

        db.organizationMemberships.push_back({ 2, 4, OrganizationRole::Owner });
        db.organizationMemberships.push_back({ 2, 5, OrganizationRole::Admin });
        db.organizationMemberships.push_back({ 2, 6, OrganizationRole::Member });

        // 4. REPOSITORIES

        for (size_t i = 1; i <= 10; i++)
        {
            RepositoryEntity repository;

            repository.userId = i;
            repository.organizationId = 0;
            repository.id = i;
            repository.name = "project-user-" + std::to_string(i);
            repository.about = "Personal development project.";
            repository.languageId = 1;
            repository.stars = static_cast<int>(i * 10);
            repository.forks = static_cast<int>(i * 2);
            repository.isPublic = true;
            repository.creationDate = { 1, 1, 2025 };

            db.repositories.push_back(repository);
        }

        db.repositories.push_back({
            0, 1, 11, "opentech-platform",
            "Main OpenTech organization project.",
            2, 150, 30, true, { 10, 2, 2025 }
        });

        db.repositories.push_back({
            0, 2, 12, "codelab-system",
            "Main CodeLab organization project.",
            3, 200, 45, true, { 15, 3, 2025 }
        });

        // 5. COMMITS

        for (size_t repoId = 1; repoId <= 12; repoId++)
        {
            string firstCommitId = string(32, '0') +
                (repoId < 10 ? "0000000" : "000000") +
                std::to_string(repoId);

            string secondCommitId = string(32, '0') +
                (repoId + 12 < 10 ? "0000000" : "000000") +
                std::to_string(repoId + 12);

            CommitEntity firstCommit;

            firstCommit.repositoryId = repoId;
            firstCommit.id = firstCommitId;
            firstCommit.title = "Initial project structure";
            firstCommit.message = "Create initial project files.";
            firstCommit.authorId = repoId <= 10 ? repoId : repoId - 10;
            firstCommit.parentCommitId = "";
            firstCommit.publishDate = { 2, 1, 2025 };

            db.commits.push_back(firstCommit);

            CommitEntity secondCommit;

            secondCommit.repositoryId = repoId;
            secondCommit.id = secondCommitId;
            secondCommit.title = "Add main functionality";
            secondCommit.message = "Implement the main project functionality.";
            secondCommit.authorId = repoId <= 10 ? repoId : repoId - 10;
            secondCommit.parentCommitId = firstCommitId;
            secondCommit.publishDate = { 5, 1, 2025 };

            db.commits.push_back(secondCommit);
        }

        // 6. BRANCHES

        for (size_t repoId = 1; repoId <= 12; repoId++)
        {
            size_t firstBranchId = (repoId - 1) * 2 + 1;
            size_t secondBranchId = firstBranchId + 1;

            string firstCommitId = string(32, '0') +
                (repoId < 10 ? "0000000" : "000000") +
                std::to_string(repoId);

            string secondCommitId = string(32, '0') +
                (repoId + 12 < 10 ? "0000000" : "000000") +
                std::to_string(repoId + 12);

            db.branches.push_back({
                repoId, firstBranchId, "main", secondCommitId
            });

            db.branches.push_back({
                repoId, secondBranchId, "develop", firstCommitId
            });
        }

        // 7. ISSUES

        for (size_t repoId = 1; repoId <= 12; repoId++)
        {
            size_t issueId = repoId;

            IssueEntity issue;

            issue.repositoryId = repoId;
            issue.id = issueId;
            issue.title = "Improve project functionality";
            issue.description = "Review and improve an existing feature.";
            issue.authorId = repoId <= 10 ? repoId : repoId - 10;
            issue.priority = 3;
            issue.publishDate = { 10, 2, 2025 };

            db.issues.push_back(issue);
        }

        // 8. PULL REQUESTS

        for (size_t repoId = 1; repoId <= 12; repoId++)
        {
            size_t branchId = (repoId - 1) * 2 + 1;

            string mergedCommitId = string(32, '0') +
                (repoId + 12 < 10 ? "0000000" : "000000") +
                std::to_string(repoId + 12);

            PullRequestEntity pullRequest;

            pullRequest.repositoryId = repoId;
            pullRequest.id = repoId;
            pullRequest.title = "Implement new feature";
            pullRequest.description = "Add improvements to the project.";
            pullRequest.authorId = repoId <= 10 ? repoId : repoId - 10;
            pullRequest.targetBranchId = branchId;
            pullRequest.sourceBranchId = branchId + 1;
            pullRequest.mergedCommitId = repoId % 2 == 0 ? mergedCommitId : "";
            pullRequest.priority = 2;
            pullRequest.state = repoId % 2 == 0
                ? PullRequestState::Merged
                : PullRequestState::Open;
            pullRequest.publishDate = { 15, 2, 2025 };

            db.pullRequests.push_back(pullRequest);
        }

        // 9. DISCUSSIONS

        db.discussions.push_back({
            1, 1, "How should we organize the project architecture?",
            1, { 20, 2, 2025 }
        });

        db.discussions.push_back({
            2, 2, "Suggestions for future improvements.",
            2, { 21, 2, 2025 }
        });

        db.discussions.push_back({
            11, 3, "Ideas for the OpenTech platform.",
            3, { 22, 2, 2025 }
        });

        // 10. COMMENTS

        db.comments.push_back({
            1, 2, 1, CommentTargetType::Issue,
            "I am working on this issue.",
            { 11, 2, 2025 }
        });

        db.comments.push_back({
            2, 3, 1, CommentTargetType::PullRequest,
            "The implementation looks good.",
            { 16, 2, 2025 }
        });

        db.comments.push_back({
            3, 4, 1, CommentTargetType::Discussion,
            "I agree with this proposal.",
            { 22, 2, 2025 }
        });

        // 11. LABELS

        for (size_t repoId = 1; repoId <= 12; repoId++)
        {
            LabelEntity label;

            label.id = repoId;
            label.repositoryId = repoId;
            label.name = "enhancement";
            label.description = "Feature improvement.";

            db.labels.push_back(label);
        }

        // 12. ISSUE LABELS

        for (size_t repoId = 1; repoId <= 12; repoId++)
        {
            db.issueLabels.push_back({
                repoId, repoId
            });
        }

        // 13. PULL REQUEST LABELS

        for (size_t repoId = 1; repoId <= 12; repoId++)
        {
            db.pullRequestLabels.push_back({
                repoId, repoId
            });
        }

        // 14. MILESTONES

        db.milestones.push_back({
            1, 1, "First version",
            "Complete the initial project functionality.",
            { 30, 6, 2025 }
        });

        db.milestones.push_back({
            2, 2, "Second version",
            "Add new features and improvements.",
            { 30, 7, 2025 }
        });

        db.milestones.push_back({
            3, 11, "Organization release",
            "Prepare the first organization release.",
            { 30, 8, 2025 }
        });

        // 15. REVIEWS

        db.reviews.push_back({
            1, 1, 2, "Approved. Good implementation.",
            ReviewState::Approved, { 17, 2, 2025 }
        });

        db.reviews.push_back({
            2, 2, 3, "Some changes are required.",
            ReviewState::ChangesRequested, { 18, 2, 2025 }
        });

        db.reviews.push_back({
            3, 3, 4, "Looks good to me.",
            ReviewState::Commented, { 19, 2, 2025 }
        });

        // 16. TAGS

        for (size_t repoId = 1; repoId <= 12; repoId++)
        {
            string commitId = string(32, '0') +
                (repoId + 12 < 10 ? "0000000" : "000000") +
                std::to_string(repoId + 12);

            db.tags.push_back({
                repoId,
                repoId,
                "v1.0.0",
                commitId
            });
        }

        // 17. RELEASES

        db.releases.push_back({
            1, 1, 1, "Version 1.0.0",
            "First stable release.",
            { 20, 3, 2025 }
        });

        db.releases.push_back({
            2, 2, 2, "Version 1.0.0",
            "Initial release of the project.",
            { 22, 3, 2025 }
        });

        db.releases.push_back({
            3, 11, 11, "OpenTech 1.0.0",
            "First release of the OpenTech platform.",
            { 25, 3, 2025 }
        });

        // 18. NEWS

        db.news.push_back({
            1, "Platform update",
            "The platform has received new improvements.",
            "Updates", { 1, 4, 2025 }
        });

        db.news.push_back({
            2, "New development tools",
            "New tools are available for developers.",
            "Development", { 5, 4, 2025 }
        });

        db.news.push_back({
            3, "Community announcement",
            "The community continues to grow.",
            "Community", { 10, 4, 2025 }
        });

        return db;
    }
};