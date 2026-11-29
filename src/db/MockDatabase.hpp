#pragma once

#include <vector>

#include "src/app/repositories/Database.hpp"


struct MockDatabase
{
    std::vector<UserEntity> users;
    std::vector<OrganizationEntity> organizations;
    std::vector<OrganizationMembershipEntity> organizationMemberships;
    std::vector<RepositoryEntity> repositories;
    std::vector<CommitEntity> commits;
    std::vector<BranchEntity> branches;
    std::vector<IssueEntity> issues;
    std::vector<PullRequestEntity> pullRequests;
    std::vector<DiscussionEntity> discussions;
    std::vector<CommentEntity> comments;
    std::vector<LabelEntity> labels;
    std::vector<IssueLabelEntity> issueLabels;
    std::vector<PullRequestLabelEntity> pullRequestLabels;
    std::vector<MilestoneEntity> milestones;
    std::vector<ReviewEntity> reviews;
    std::vector<TagEntity> tags;
    std::vector<ReleaseEntity> releases;
    std::vector<NewsEntity> news;
};