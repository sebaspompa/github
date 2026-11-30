#pragma once

#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

#include "MockDatabase.hpp"

using std::size_t;
using std::string;
using std::vector;

struct EntityGenerator
{
    struct Config
    {
        size_t users;
        size_t organizations;
        size_t news;
        size_t records;
        size_t commentsPerDiscussion;
    };

private:
    // GENERADOR ALEATORIO

    std::mt19937 generator{std::random_device{}()};

    size_t randomNumber(size_t min, size_t max)
    {
        std::uniform_int_distribution<size_t> distribution(min, max);
        return distribution(generator);
    }

    // DATOS ESTÁTICOS

    inline static const vector<string> usernames = {
        "alex", "carlos", "ana", "mateo", "sofia",
        "diego", "valeria", "lucas", "camila", "javier"
    };

    inline static const vector<string> firstNames = {
        "Carlos", "Ana", "Mateo", "Sofia", "Diego",
        "Valeria", "Lucas", "Camila", "Javier", "Elena"
    };

    inline static const vector<string> lastNames = {
        "Quispe", "Garcia", "Rodriguez", "Fernandez",
        "Lopez", "Martinez", "Perez", "Gomez", "Sanchez"
    };

    inline static const vector<string> locations = {
        "Lima", "Arequipa", "Cusco", "Trujillo",
        "Piura", "Chiclayo", "Ica", "Tacna"
    };

    inline static const vector<string> descriptions = {
        "Improve the existing functionality and optimize its implementation.",
        "Review the current implementation and correct unexpected behavior.",
        "Add the necessary validations to improve application reliability.",
        "Optimize the internal processes and improve performance.",
        "Refactor the existing components to improve maintainability.",
        "Investigate the reported problem and implement a suitable solution."
    };

    inline static const vector<string> comments = {
        "I have reviewed this implementation. It looks good.",
        "We should consider improving this approach.",
        "I found a possible edge case that needs attention.",
        "This solution works correctly in my tests.",
        "Could we simplify this implementation?",
        "I agree with the proposed changes.",
        "The implementation needs additional validations.",
        "Everything looks correct after testing."
    };

    inline static const vector<string> issueTitles = {
        "Fix authentication validation",
        "Improve database performance",
        "Resolve unexpected application behavior",
        "Add pagination to the results",
        "Correct data synchronization",
        "Optimize memory consumption",
        "Improve error handling",
        "Update the configuration system",
        "Improve input validation",
        "Add support for additional filters"
    };

    inline static const vector<string> repositoryNames = {
        "web-platform", "api-service", "data-engine",
        "task-manager", "inventory-system", "cloud-tools",
        "automation-suite", "dev-dashboard", "code-analyzer",
        "management-system"
    };

    inline static const vector<string> labelNames = {
        "enhancement", "bug", "documentation",
        "feature", "performance", "security",
        "refactor", "testing", "urgent"
    };

    inline static const vector<string> newsCategories = {
        "Updates", "Development", "Community",
        "Security", "Announcements", "Technology"
    };

    // FUNCIONES AUXILIARES

    Date randomDate()
    {
        return {
            static_cast<int>(randomNumber(1, 28)),
            static_cast<int>(randomNumber(1, 12)),
            static_cast<int>(randomNumber(2023, 2026))
        };
    }

    string makeCommitId(size_t id)
    {
        string value = std::to_string(id);

        if (value.length() >= 40)
        {
            return value;
        }

        return string(40 - value.length(), '0') + value;
    }

    string randomUsername(size_t id)
    {
        return usernames[randomNumber(0, usernames.size() - 1)] + "_" + std::to_string(id);
    }

    string randomPersonName()
    {
        return firstNames[randomNumber(0, firstNames.size() - 1)] + " " + lastNames[randomNumber(0, lastNames.size() - 1)];
    }

    string randomLocation()
    {
        return locations[randomNumber(0, locations.size() - 1)];
    }

    string randomDescription()
    {
        return descriptions[randomNumber(0, descriptions.size() - 1)];
    }

    string randomComment()
    {
        return comments[randomNumber(0, comments.size() - 1)];
    }

    string randomIssueTitle()
    {
        return issueTitles[randomNumber(0, issueTitles.size() - 1)];
    }

    string randomRepositoryName(size_t id)
    {
        return repositoryNames[randomNumber(0, repositoryNames.size() - 1)] + "-" + std::to_string(id);
    }

    // 1. USERS

    void generateUsers(MockDatabase &db, size_t n)
    {
        for (size_t i = 1; i <= n; i++)
        {
            UserEntity user;

            user.id = i;
            user.username = randomUsername(i);
            user.name = randomPersonName();
            user.bio = randomDescription();
            user.location = randomLocation();
            user.joinDate = randomDate();

            db.users.push_back(user);
        }
    }

    // 2. ORGANIZATIONS

    void generateOrganizations(MockDatabase &db, size_t n)
    {
        for (size_t i = 1; i <= n; i++)
        {
            OrganizationEntity organization;

            organization.id = i;
            organization.name = "Organization-" + std::to_string(i);
            organization.description = randomDescription();
            organization.location = randomLocation();

            db.organizations.push_back(organization);
        }
    }

    // 3. ORGANIZATION MEMBERSHIPS

    void generateOrganizationMemberships(MockDatabase &db, size_t nUsers, size_t nOrganizations)
    {
        for (size_t i = 1; i <= nOrganizations; i++)
        {
            size_t ownerId = randomNumber(1, nUsers);

            db.organizationMemberships.push_back({i, ownerId, OrganizationRole::Owner});

            if (nUsers > 1)
            {
                size_t memberId = randomNumber(1, nUsers);

                while (memberId == ownerId)
                {
                    memberId = randomNumber(1, nUsers);
                }

                db.organizationMemberships.push_back({i, memberId, OrganizationRole::Member});
            }
        }
    }

    size_t randomContributor(const MockDatabase &db, size_t repositoryId, size_t nUsers)
    {
        const size_t communitySize = 100;
        const size_t ownerId = db.repositories[repositoryId - 1].userId;
        const size_t firstId = (ownerId - 1) / communitySize * communitySize + 1;
        const size_t lastId = std::min(firstId + communitySize - 1, nUsers);

        return randomNumber(firstId, lastId);
    }

    // 4. REPOSITORIES

    void generateRepositories(MockDatabase &db, size_t k, size_t nUsers)
    {
        for (size_t i = 1; i <= k; i++)
        {
            RepositoryEntity repository;

            repository.userId = randomNumber(1, nUsers);
            repository.organizationId = 0;
            repository.id = i;
            repository.name = randomRepositoryName(i);
            repository.about = randomDescription();
            repository.languageId = 1;
            repository.stars = randomNumber(0, 5000);
            repository.forks = randomNumber(0, 1000);
            repository.isPublic = randomNumber(0, 1) == 1;
            repository.creationDate = randomDate();

            db.repositories.push_back(repository);
        }
    }

    // 5. COMMITS

    void generateCommits(MockDatabase &db, size_t k, size_t nUsers)
    {
        for (size_t i = 1; i <= k; i++)
        {
            CommitEntity commit;

            commit.repositoryId = i;
            commit.id = makeCommitId(i);
            commit.title = "Implement project functionality";
            commit.message = randomDescription();
            commit.authorId = randomContributor(db, i, nUsers);
            commit.parentCommitId = "";
            commit.publishDate = randomDate();

            db.commits.push_back(commit);
        }
    }

    // 6. BRANCHES

    void generateBranches(MockDatabase &db, size_t k)
    {
        size_t branchId = 1;

        for (size_t i = 1; i <= k; i++)
        {
            string commitId = makeCommitId(i);

            db.branches.push_back({i, branchId++, "main", commitId});
            db.branches.push_back({i, branchId++, "develop", commitId});
        }
    }

    // 7. ISSUES

    void generateIssues(MockDatabase &db, size_t k, size_t nUsers)
    {
        for (size_t i = 1; i <= k; i++)
        {
            IssueEntity issue;

            issue.repositoryId = randomNumber(1, k);
            issue.id = i;
            issue.title = randomIssueTitle();
            issue.description = randomDescription();
            issue.authorId = randomContributor(db, issue.repositoryId, nUsers);
            issue.priority = randomNumber(1, 5);
            issue.publishDate = randomDate();

            db.issues.push_back(issue);
        }
    }

    // 8. PULL REQUESTS

    void generatePullRequests(MockDatabase &db, size_t k, size_t nUsers)
    {
        for (size_t i = 1; i <= k; i++)
        {
            size_t repositoryId = randomNumber(1, k);
            size_t firstBranchId = (repositoryId - 1) * 2 + 1;

            PullRequestEntity pullRequest;

            pullRequest.repositoryId = repositoryId;
            pullRequest.id = i;
            pullRequest.title = "Implement feature #" + std::to_string(i);
            pullRequest.description = randomDescription();
            pullRequest.authorId = randomContributor(db, repositoryId, nUsers);
            pullRequest.targetBranchId = firstBranchId;
            pullRequest.sourceBranchId = firstBranchId + 1;
            pullRequest.priority = randomNumber(1, 5);
            pullRequest.state = static_cast<PullRequestState>(randomNumber(0, 2));

            if (pullRequest.state == PullRequestState::Merged)
            {
                pullRequest.mergedCommitId = makeCommitId(repositoryId);
            }
            else
            {
                pullRequest.mergedCommitId = "";
            }

            pullRequest.publishDate = randomDate();

            db.pullRequests.push_back(pullRequest);
        }
    }

    // 9. DISCUSSIONS

    void generateDiscussions(MockDatabase &db, size_t k, size_t nUsers)
    {
        for (size_t i = 1; i <= k; i++)
        {
            DiscussionEntity discussion;

            discussion.repositoryId = randomNumber(1, k);
            discussion.id = i;
            discussion.content = randomIssueTitle() + ". " + randomDescription();
            discussion.authorId = randomContributor(db, discussion.repositoryId, nUsers);
            discussion.publishDate = randomDate();

            db.discussions.push_back(discussion);
        }
    }

    // 10. COMMENTS

    void generateComments(MockDatabase &db, size_t commentsPerDiscussion, size_t nUsers)
    {
        size_t commentId = 1;

        // Comentarios de las discusiones.

        for (size_t i = 0; i < db.discussions.size(); i++)
        {
            for (size_t j = 0; j < commentsPerDiscussion; j++)
            {
                CommentEntity comment;

                comment.id = commentId++;
                comment.authorId = randomNumber(1, nUsers);
                comment.targetId = db.discussions[i].id;
                comment.targetType = CommentTargetType::Discussion;
                comment.content = randomComment();
                comment.publishDate = randomDate();

                db.comments.push_back(comment);
            }
        }

        // Comentarios de los issues.

        for (size_t i = 0; i < db.issues.size(); i++)
        {
            CommentEntity comment;

            comment.id = commentId++;
            comment.authorId = randomNumber(1, nUsers);
            comment.targetId = db.issues[i].id;
            comment.targetType = CommentTargetType::Issue;
            comment.content = randomComment();
            comment.publishDate = randomDate();

            db.comments.push_back(comment);
        }

        // Comentarios de las pull requests.

        for (size_t i = 0; i < db.pullRequests.size(); i++)
        {
            CommentEntity comment;

            comment.id = commentId++;
            comment.authorId = randomNumber(1, nUsers);
            comment.targetId = db.pullRequests[i].id;
            comment.targetType = CommentTargetType::PullRequest;
            comment.content = randomComment();
            comment.publishDate = randomDate();

            db.comments.push_back(comment);
        }
    }

    // 11. LABELS

    void generateLabels(MockDatabase &db, size_t k)
    {
        for (size_t i = 1; i <= k; i++)
        {
            LabelEntity label;

            label.id = i;
            label.repositoryId = i;
            label.name = labelNames[randomNumber(0, labelNames.size() - 1)];
            label.description = randomDescription();

            db.labels.push_back(label);
        }
    }

    // 12. ISSUE LABELS

    void generateIssueLabels(MockDatabase &db)
    {
        for (size_t i = 0; i < db.issues.size(); i++)
        {
            db.issueLabels.push_back({db.issues[i].id, db.issues[i].repositoryId});
        }
    }

    // 13. PULL REQUEST LABELS

    void generatePullRequestLabels(MockDatabase &db)
    {
        for (size_t i = 0; i < db.pullRequests.size(); i++)
        {
            db.pullRequestLabels.push_back({db.pullRequests[i].id, db.pullRequests[i].repositoryId});
        }
    }

    // 14. MILESTONES

    void generateMilestones(MockDatabase &db, size_t k)
    {
        for (size_t i = 1; i <= k; i++)
        {
            MilestoneEntity milestone;

            milestone.id = i;
            milestone.repositoryId = randomNumber(1, k);
            milestone.title = "Milestone " + std::to_string(i);
            milestone.description = randomDescription();
            milestone.dueDate = randomDate();

            db.milestones.push_back(milestone);
        }
    }

    // 15. REVIEWS

    void generateReviews(MockDatabase &db, size_t k, size_t nUsers)
    {
        for (size_t i = 1; i <= k; i++)
        {
            ReviewEntity review;

            review.id = i;
            review.pullRequestId = i;
            review.reviewerId = randomNumber(1, nUsers);
            review.comment = randomComment();
            review.state = static_cast<ReviewState>(randomNumber(0, 2));
            review.publishDate = randomDate();

            db.reviews.push_back(review);
        }
    }

    // 16. TAGS

    void generateTags(MockDatabase &db, size_t k)
    {
        for (size_t i = 1; i <= k; i++)
        {
            TagEntity tag;

            tag.id = i;
            tag.repositoryId = i;
            tag.name = "v1.0." + std::to_string(i);
            tag.commitId = makeCommitId(i);

            db.tags.push_back(tag);
        }
    }

    // 17. RELEASES

    void generateReleases(MockDatabase &db, size_t k)
    {
        for (size_t i = 1; i <= k; i++)
        {
            ReleaseEntity release;

            release.id = i;
            release.repositoryId = i;
            release.tagId = i;
            release.title = "Version 1.0." + std::to_string(i);
            release.description = randomDescription();
            release.publishDate = randomDate();

            db.releases.push_back(release);
        }
    }

    // 18. NEWS

    void generateNews(MockDatabase &db, size_t n)
    {
        for (size_t i = 1; i <= n; i++)
        {
            NewsEntity news;

            news.id = i;
            news.title = "Platform news #" + std::to_string(i);
            news.content = randomDescription();
            news.category = newsCategories[randomNumber(0, newsCategories.size() - 1)];
            news.publishDate = randomDate();

            db.news.push_back(news);
        }
    }

public:
    MockDatabase generate(const Config &config)
    {
        MockDatabase db;

        size_t nUsers = config.users < 1 ? 1 : config.users;
        size_t k = config.records;

        generateUsers(db, nUsers);
        generateOrganizations(db, config.organizations);

        if (config.organizations > 0)
        {
            generateOrganizationMemberships(db, nUsers, config.organizations);
        }

        generateRepositories(db, k, nUsers);
        generateCommits(db, k, nUsers);
        generateBranches(db, k);

        if (k > 0)
        {
            generateIssues(db, k, nUsers);
            generatePullRequests(db, k, nUsers);
            generateDiscussions(db, k, nUsers);

            generateLabels(db, k);
            generateIssueLabels(db);
            generatePullRequestLabels(db);

            generateMilestones(db, k);
            generateReviews(db, k, nUsers);
            generateTags(db, k);
            generateReleases(db, k);
        }

        generateComments(db, config.commentsPerDiscussion, nUsers);
        generateNews(db, config.news);

        return db;
    }
};
