#pragma once

#include "src/app/repositories/UserRepository.hpp"
#include "src/app/repositories/RepositoryRepository.hpp"
#include "src/app/repositories/BranchRepository.hpp"
#include "src/app/repositories/CommitRepository.hpp"
#include "src/app/repositories/PullRequestRepository.hpp"
#include "src/app/repositories/IssueRepository.hpp"
#include "src/app/repositories/DiscussionRepository.hpp"
#include "src/app/repositories/OrganizationRepository.hpp"
#include "src/app/repositories/OrganizationMembershipRepository.hpp"
#include "src/app/repositories/CommentRepository.hpp"
#include "src/app/repositories/LabelRepository.hpp"
#include "src/app/repositories/IssueLabelRepository.hpp"
#include "src/app/repositories/PullRequestLabelRepository.hpp"
#include "src/app/repositories/MilestoneRepository.hpp"
#include "src/app/repositories/ReviewRepository.hpp"
#include "src/app/repositories/TagRepository.hpp"
#include "src/app/repositories/ReleaseRepository.hpp"
#include "src/app/repositories/NewsRepository.hpp"

#include "src/app/repositories/paths.hpp"

struct Database
{
public:
    UserRepository userRepository { Paths::Storage::System::users.string() };
    OrganizationRepository organizationRepository { Paths::Storage::System::organizations.string() };
    OrganizationMembershipRepository organizationMembershipRepository { Paths::Storage::System::organizationMemberships.string() };

    RepositoryRepository repositoryRepository { Paths::Storage::System::repositories.string() };

    BranchRepository branchRepository { Paths::Storage::System::branches.string() };
    CommitRepository commitRepository { Paths::Storage::System::commits.string() };

    PullRequestRepository pullRequestRepository { Paths::Storage::System::pullRequests.string() };
    IssueRepository issueRepository { Paths::Storage::System::issues.string() };
    DiscussionRepository discussionRepository { Paths::Storage::System::discussions.string() };
    CommentRepository commentRepository { Paths::Storage::System::comments.string() };

    LabelRepository labelRepository { Paths::Storage::System::labels.string() };
    IssueLabelRepository issueLabelRepository { Paths::Storage::System::issueLabels.string() };
    PullRequestLabelRepository pullRequestLabelRepository { Paths::Storage::System::pullRequestLabels.string() };

    MilestoneRepository milestoneRepository { Paths::Storage::System::milestones.string() };
    ReviewRepository reviewRepository { Paths::Storage::System::reviews.string() };
    TagRepository tagRepository { Paths::Storage::System::tags.string() };
    ReleaseRepository releaseRepository { Paths::Storage::System::releases.string() };

    NewsRepository newsRepository { Paths::Storage::System::news.string() };

private:
    Database() = default;

    ~Database() = default;

public:
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    static Database &instance()
    {
        static Database instance;
        return instance;
    }
};