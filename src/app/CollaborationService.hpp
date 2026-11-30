#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "src/app/repositories/Database.hpp"
#include "src/data_structures/Graph.hpp"

struct RelatedUser
{
    uint64_t id;
    unsigned int level;
};

struct Community
{
    std::vector<uint64_t> userIds;
    std::vector<uint64_t> repositoryIds;
};

class CollaborationService
{
private:
    Graph<std::string> graph;
    std::vector<Community> communityList;

    static std::string userNode(uint64_t id)
    {
        return "u" + std::to_string(id);
    }

    static std::string repositoryNode(uint64_t id)
    {
        return "r" + std::to_string(id);
    }

    static uint64_t nodeId(const std::string &node)
    {
        return std::stoull(node.substr(1));
    }

    void addContribution(uint64_t userId, uint64_t repositoryId)
    {
        if (userId != 0)
        {
            graph.addEdge(userNode(userId), repositoryNode(repositoryId));
        }
    }

    void buildGraph()
    {
        Database &database = Database::instance();
        const RepositoryRepository &repositories = database.repositoryRepository;

        for (const RepositoryEntity &repository : repositories.findAll(repositories.count()))
        {
            addContribution(repository.userId, repository.id);

            for (const CommitEntity &commit : database.commitRepository.findByRepositoryId(repository.id))
            {
                addContribution(commit.authorId, repository.id);
            }

            for (const IssueEntity &issue : database.issueRepository.findByRepositoryId(repository.id))
            {
                addContribution(issue.authorId, repository.id);
            }

            for (const PullRequestEntity &pullRequest : database.pullRequestRepository.findByRepositoryId(repository.id))
            {
                addContribution(pullRequest.authorId, repository.id);
            }

            for (const DiscussionEntity &discussion : database.discussionRepository.findByRepositoryId(repository.id))
            {
                addContribution(discussion.authorId, repository.id);
            }
        }
    }

    void buildCommunities()
    {
        for (const std::vector<std::string> &component : graph.connectedComponents())
        {
            Community community;

            for (const std::string &node : component)
            {
                if (node.front() == 'u')
                {
                    community.userIds.push_back(nodeId(node));
                }
                else
                {
                    community.repositoryIds.push_back(nodeId(node));
                }
            }

            std::sort(community.userIds.begin(), community.userIds.end());
            std::sort(community.repositoryIds.begin(), community.repositoryIds.end());

            communityList.push_back(std::move(community));
        }

        std::sort(communityList.begin(), communityList.end(),
                  [](const Community &a, const Community &b)
                  {
                      if (a.userIds.size() != b.userIds.size())
                      {
                          return a.userIds.size() > b.userIds.size();
                      }

                      return a.userIds < b.userIds;
                  });
    }

public:
    CollaborationService()
    {
        buildGraph();
        buildCommunities();
    }

    std::vector<uint64_t> repositoriesOf(uint64_t userId) const
    {
        std::vector<uint64_t> result;

        for (const std::string &node : graph.neighbors(userNode(userId)))
        {
            result.push_back(nodeId(node));
        }

        std::sort(result.begin(), result.end());

        return result;
    }

    std::vector<RelatedUser> relatedUsers(uint64_t userId) const
    {
        std::vector<RelatedUser> result;

        for (const auto &item : graph.bfs(userNode(userId)))
        {
            if (item.first.front() == 'u' && item.second > 0)
            {
                result.push_back({nodeId(item.first), item.second / 2});
            }
        }

        return result;
    }

    const std::vector<Community> &communities() const
    {
        return communityList;
    }

    std::size_t communityNumberOf(uint64_t userId) const
    {
        for (std::size_t i = 0; i < communityList.size(); ++i)
        {
            const std::vector<uint64_t> &users = communityList[i].userIds;

            if (std::binary_search(users.begin(), users.end(), userId))
            {
                return i + 1;
            }
        }

        return 0;
    }
};
