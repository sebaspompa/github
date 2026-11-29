#pragma once

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "src/db/MockDatabase.hpp"

namespace fs = std::filesystem;

class DatabaseExporter
{
private:
    template <typename T, typename Writer>
    static void writeCollection(const fs::path &path, const std::vector<T> &collection, Writer writer)
    {
        std::ofstream file(path, std::ios::trunc);

        if (!file.is_open())
            throw std::runtime_error("Could not open file: " + path.string());

        for (const T &entity : collection)
        {
            writer(file, entity);
            file << '\n';
        }

        file.close();
    }

    static void writeDate(std::ofstream &file, const Date &date)
    {
        file << date.day << '|'
             << date.month << '|'
             << date.year;
    }

public:
    static void saveAll(const MockDatabase &db)
    {
        fs::create_directories(Paths::Storage::System::path);

        // 1. USERS

        writeCollection(Paths::Storage::System::users, db.users,
            [](std::ofstream &file, const UserEntity &entity)
            {
                file << entity.id << '|'
                     << entity.username << '|'
                     << entity.name << '|'
                     << entity.bio << '|'
                     << entity.location << '|';

                writeDate(file, entity.joinDate);
            });

        // 2. ORGANIZATIONS

        writeCollection(Paths::Storage::System::organizations, db.organizations,
            [](std::ofstream &file, const OrganizationEntity &entity)
            {
                file << entity.id << '|'
                     << entity.name << '|'
                     << entity.description << '|'
                     << entity.location;
            });

        // 3. ORGANIZATION MEMBERSHIPS

        writeCollection(Paths::Storage::System::organizationMemberships, db.organizationMemberships,
            [](std::ofstream &file, const OrganizationMembershipEntity &entity)
            {
                file << entity.organizationId << '|'
                     << entity.userId << '|'
                     << static_cast<int>(entity.role);
            });

        // 4. REPOSITORIES

        writeCollection(Paths::Storage::System::repositories, db.repositories,
            [](std::ofstream &file, const RepositoryEntity &entity)
            {
                file << entity.userId << '|'
                     << entity.organizationId << '|'
                     << entity.id << '|'
                     << entity.name << '|'
                     << entity.about << '|'
                     << entity.languageId << '|'
                     << entity.stars << '|'
                     << entity.forks << '|'
                     << entity.isPublic << '|';

                writeDate(file, entity.creationDate);
            });

        // 5. COMMITS

        writeCollection(Paths::Storage::System::commits, db.commits,
            [](std::ofstream &file, const CommitEntity &entity)
            {
                file << entity.repositoryId << '|'
                     << entity.id << '|'
                     << entity.title << '|'
                     << entity.message << '|'
                     << entity.authorId << '|'
                     << entity.parentCommitId << '|';

                writeDate(file, entity.publishDate);
            });

        // 6. BRANCHES

        writeCollection(Paths::Storage::System::branches, db.branches,
            [](std::ofstream &file, const BranchEntity &entity)
            {
                file << entity.repositoryId << '|'
                     << entity.id << '|'
                     << entity.name << '|'
                     << entity.commitId;
            });

        // 7. ISSUES

        writeCollection(Paths::Storage::System::issues, db.issues,
            [](std::ofstream &file, const IssueEntity &entity)
            {
                file << entity.repositoryId << '|'
                     << entity.id << '|'
                     << entity.title << '|'
                     << entity.description << '|'
                     << entity.authorId << '|'
                     << entity.priority << '|';

                writeDate(file, entity.publishDate);
            });

        // 8. PULL REQUESTS

        writeCollection(Paths::Storage::System::pullRequests, db.pullRequests,
            [](std::ofstream &file, const PullRequestEntity &entity)
            {
                file << entity.repositoryId << '|'
                     << entity.id << '|'
                     << entity.title << '|'
                     << entity.description << '|'
                     << entity.authorId << '|'
                     << entity.targetBranchId << '|'
                     << entity.sourceBranchId << '|'
                     << entity.mergedCommitId << '|'
                     << entity.priority << '|'
                     << static_cast<int>(entity.state) << '|';

                writeDate(file, entity.publishDate);
            });

        // 9. DISCUSSIONS

        writeCollection(Paths::Storage::System::discussions, db.discussions,
            [](std::ofstream &file, const DiscussionEntity &entity)
            {
                file << entity.repositoryId << '|'
                     << entity.id << '|'
                     << entity.content << '|'
                     << entity.authorId << '|';

                writeDate(file, entity.publishDate);
            });

        // 10. COMMENTS

        writeCollection(Paths::Storage::System::comments, db.comments,
            [](std::ofstream &file, const CommentEntity &entity)
            {
                file << entity.id << '|'
                     << entity.authorId << '|'
                     << entity.targetId << '|'
                     << static_cast<int>(entity.targetType) << '|'
                     << entity.content << '|';

                writeDate(file, entity.publishDate);
            });

        // 11. LABELS

        writeCollection(Paths::Storage::System::labels, db.labels,
            [](std::ofstream &file, const LabelEntity &entity)
            {
                file << entity.id << '|'
                     << entity.repositoryId << '|'
                     << entity.name << '|'
                     << entity.description;
            });

        // 12. ISSUE LABELS

        writeCollection(Paths::Storage::System::issueLabels, db.issueLabels,
            [](std::ofstream &file, const IssueLabelEntity &entity)
            {
                file << entity.issueId << '|'
                     << entity.labelId;
            });

        // 13. PULL REQUEST LABELS

        writeCollection(Paths::Storage::System::pullRequestLabels, db.pullRequestLabels,
            [](std::ofstream &file, const PullRequestLabelEntity &entity)
            {
                file << entity.pullRequestId << '|'
                     << entity.labelId;
            });

        // 14. MILESTONES

        writeCollection(Paths::Storage::System::milestones, db.milestones,
            [](std::ofstream &file, const MilestoneEntity &entity)
            {
                file << entity.id << '|'
                     << entity.repositoryId << '|'
                     << entity.title << '|'
                     << entity.description << '|';

                writeDate(file, entity.dueDate);
            });

        // 15. REVIEWS

        writeCollection(Paths::Storage::System::reviews, db.reviews,
            [](std::ofstream &file, const ReviewEntity &entity)
            {
                file << entity.id << '|'
                     << entity.pullRequestId << '|'
                     << entity.reviewerId << '|'
                     << entity.comment << '|'
                     << static_cast<int>(entity.state) << '|';

                writeDate(file, entity.publishDate);
            });

        // 16. TAGS

        writeCollection(Paths::Storage::System::tags, db.tags,
            [](std::ofstream &file, const TagEntity &entity)
            {
                file << entity.id << '|'
                     << entity.repositoryId << '|'
                     << entity.name << '|'
                     << entity.commitId;
            });

        // 17. RELEASES

        writeCollection(Paths::Storage::System::releases, db.releases,
            [](std::ofstream &file, const ReleaseEntity &entity)
            {
                file << entity.id << '|'
                     << entity.repositoryId << '|'
                     << entity.tagId << '|'
                     << entity.title << '|'
                     << entity.description << '|';

                writeDate(file, entity.publishDate);
            });

        // 18. NEWS

        writeCollection(Paths::Storage::System::news, db.news,
            [](std::ofstream &file, const NewsEntity &entity)
            {
                file << entity.id << '|'
                     << entity.title << '|'
                     << entity.content << '|'
                     << entity.category << '|';

                writeDate(file, entity.publishDate);
            });
    }
};