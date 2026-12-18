// SPDX-License-Identifier: Apache-2.0
#include "AccountId.h"
#include "Endpoint.h"
#include "NodeAddress.h"
#include "NodeAddressBook.h"
#include "impl/Network.h"
#include "impl/Node.h"

#include <gtest/gtest.h>
#include <string>
#include <unordered_map>
#include <vector>

using namespace Hiero;

class NetworkUnitTests : public ::testing::Test
{
};

//-----
TEST_F(NetworkUnitTests, ConstructForMainnet)
{
  // Given / When
  Hiero::internal::Network mainnetNetwork = Hiero::internal::Network::forMainnet();

  // Then
  std::unordered_map<std::string, AccountId> networkMap;
  std::vector<AccountId> nodeAccountIds;

  EXPECT_NO_THROW(networkMap = mainnetNetwork.getNetwork());
  EXPECT_NO_THROW(nodeAccountIds = mainnetNetwork.getNodeAccountIdsForExecute(DEFAULT_MAX_ATTEMPTS));

  EXPECT_GT(networkMap.size(), 0);
  EXPECT_GT(nodeAccountIds.size(), 0);

  // Clean up
  mainnetNetwork.close();
}

TEST_F(NetworkUnitTests, ConstructForTestnet)
{
  // Given / When
  Hiero::internal::Network testnetNetwork = Hiero::internal::Network::forTestnet();

  // Then
  std::unordered_map<std::string, AccountId> networkMap;
  std::vector<AccountId> nodeAccountIds;

  EXPECT_NO_THROW(networkMap = testnetNetwork.getNetwork());
  EXPECT_NO_THROW(nodeAccountIds = testnetNetwork.getNodeAccountIdsForExecute(DEFAULT_MAX_ATTEMPTS));

  EXPECT_GT(networkMap.size(), 0);
  EXPECT_GT(nodeAccountIds.size(), 0);

  // Clean up
  testnetNetwork.close();
}

TEST_F(NetworkUnitTests, ConstructForPreviewnet)
{
  // Given / When
  Hiero::internal::Network previewnetNetwork = Hiero::internal::Network::forPreviewnet();

  // Then
  std::unordered_map<std::string, AccountId> networkMap;
  std::vector<AccountId> nodeAccountIds;

  EXPECT_NO_THROW(networkMap = previewnetNetwork.getNetwork());
  EXPECT_NO_THROW(nodeAccountIds = previewnetNetwork.getNodeAccountIdsForExecute(DEFAULT_MAX_ATTEMPTS));

  EXPECT_GT(networkMap.size(), 0);
  EXPECT_GT(nodeAccountIds.size(), 0);

  // Clean up
  previewnetNetwork.close();
}

TEST_F(NetworkUnitTests, ConstructCustomNetwork)
{
  // Given
  const std::unordered_map<std::string, AccountId> testNetwork = {
    {"2.testnet.hedera.com:50211",  AccountId(5ULL)},
    { "3.testnet.hedera.com:50211", AccountId(6ULL)}
  };

  // When
  Hiero::internal::Network customNetwork = Hiero::internal::Network::forNetwork(testNetwork);

  // Then
  std::unordered_map<std::string, AccountId> networkMap;
  std::vector<AccountId> nodeAccountIds;

  EXPECT_NO_THROW(networkMap = customNetwork.getNetwork());
  EXPECT_NO_THROW(nodeAccountIds = customNetwork.getNodeAccountIdsForExecute(DEFAULT_MAX_ATTEMPTS));

  EXPECT_GT(networkMap.size(), 0);
  EXPECT_GT(nodeAccountIds.size(), 0);

  // Clean up
  customNetwork.close();
}

TEST_F(NetworkUnitTests, GetSetLedgerIdForMainnet)
{
  // Given
  Hiero::internal::Network mainnetNetwork = Hiero::internal::Network::forMainnet();

  // When
  mainnetNetwork.setLedgerId(LedgerId::TESTNET);

  // Then
  EXPECT_EQ(mainnetNetwork.getLedgerId(), LedgerId::TESTNET);

  // Clean up
  mainnetNetwork.close();
}

TEST_F(NetworkUnitTests, GetSetTransportSecurity)
{
  // Given
  Hiero::internal::Network testnetNetwork = Hiero::internal::Network::forTestnet();

  // When
  testnetNetwork.setTransportSecurity(Hiero::internal::TLSBehavior::DISABLE);

  // Then
  EXPECT_EQ(testnetNetwork.isTransportSecurity(), Hiero::internal::TLSBehavior::DISABLE);

  // Clean up
  testnetNetwork.close();
}

TEST_F(NetworkUnitTests, GetSetGetMaxNodesPerRequest)
{
  // Given
  Hiero::internal::Network testnetNetwork = Hiero::internal::Network::forTestnet();

  // When
  testnetNetwork.setMaxNodesPerRequest(10);

  // Then
  EXPECT_EQ(testnetNetwork.getNumberOfNodesForRequest(), 10);

  // Clean up
  testnetNetwork.close();
}

TEST_F(NetworkUnitTests, VerifyCertificates)
{
  // Given
  Hiero::internal::Network testnetNetwork = Hiero::internal::Network::forTestnet();

  // When
  testnetNetwork.setVerifyCertificates(false);

  // Then
  EXPECT_EQ(testnetNetwork.isVerifyCertificates(), false);

  // Clean up
  testnetNetwork.close();
}
//-----
TEST_F(NetworkUnitTests, UpdateNodeAccountIdsMatchesAnyEndpointPort)
{
  // Given nodes on a plaintext and a TLS port, and an address book listing both ports for each node.
  const std::string host1 = "node1.example.com";
  const std::string host2 = "node2.example.com";
  Hiero::internal::Network network = Hiero::internal::Network::forNetwork({
    {host1 + ":50211",  AccountId(3ULL)},
    { host2 + ":50212", AccountId(4ULL)}
  });

  const std::vector<Endpoint> endpoints1 = { Endpoint().setDomainName(host1).setPort(50212U),
                                             Endpoint().setDomainName(host1).setPort(50211U) };
  const std::vector<Endpoint> endpoints2 = { Endpoint().setDomainName(host2).setPort(50211U),
                                             Endpoint().setDomainName(host2).setPort(50212U) };
  const NodeAddressBook addressBook =
    NodeAddressBook().setNodeAddresses({ NodeAddress().setAccountId(AccountId(1510ULL)).setEndpoints(endpoints1),
                                         NodeAddress().setAccountId(AccountId(1511ULL)).setEndpoints(endpoints2) });

  // When
  network.updateNodeAccountIds(addressBook);

  // Then
  const std::unordered_map<std::string, AccountId> networkMap = network.getNetwork();
  ASSERT_EQ(networkMap.size(), 2);
  EXPECT_EQ(networkMap.at(host1 + ":50211"), AccountId(1510ULL));
  EXPECT_EQ(networkMap.at(host2 + ":50212"), AccountId(1511ULL));

  // Node selection looks nodes up by account ID, so the account-to-node map must follow the rename too.
  const auto renamedNode1 = network.getNodeProxies(AccountId(1510ULL));
  const auto renamedNode2 = network.getNodeProxies(AccountId(1511ULL));
  ASSERT_EQ(renamedNode1.size(), 1);
  ASSERT_EQ(renamedNode2.size(), 1);
  EXPECT_EQ(renamedNode1.front()->getAddress().toString(), host1 + ":50211");
  EXPECT_EQ(renamedNode2.front()->getAddress().toString(), host2 + ":50212");
  EXPECT_TRUE(network.getNodeProxies(AccountId(3ULL)).empty());
  EXPECT_TRUE(network.getNodeProxies(AccountId(4ULL)).empty());

  // Clean up
  network.close();
}
