extern "C" {
#include "paradime/types.h"
#include "paradime/utility/list.h"
}

#include <gtest/gtest.h>

namespace
{

struct Item {
    uint32_t value;
    paradime_list_node_t node;
};

} // namespace

class ListTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        ASSERT_EQ(paradime_list_init(&list), PARADIME_OK);
    }

    paradime_list_t list = {};
    Item items[4] = {{10U, {}}, {20U, {}}, {30U, {}}, {40U, {}}};
};

TEST_F(ListTest, StartsEmpty)
{
    EXPECT_TRUE(paradime_list_is_empty(&list));
    EXPECT_EQ(paradime_list_count(&list), 0U);
    EXPECT_EQ(paradime_list_first(&list), nullptr);
}

TEST_F(ListTest, AppendLinksNodesInOrder)
{
    ASSERT_EQ(paradime_list_append(&list, &items[0].node), PARADIME_OK);
    ASSERT_EQ(paradime_list_append(&list, &items[1].node), PARADIME_OK);

    EXPECT_FALSE(paradime_list_is_empty(&list));
    EXPECT_EQ(paradime_list_count(&list), 2U);
    EXPECT_EQ(paradime_list_first(&list), &items[0].node);
    EXPECT_EQ(paradime_list_next(&list, &items[0].node), &items[1].node);
    EXPECT_EQ(paradime_list_next(&list, &items[1].node), nullptr);
}

TEST_F(ListTest, PrependPutsNodeFirst)
{
    ASSERT_EQ(paradime_list_append(&list, &items[0].node), PARADIME_OK);
    ASSERT_EQ(paradime_list_prepend(&list, &items[1].node), PARADIME_OK);

    EXPECT_EQ(paradime_list_first(&list), &items[1].node);
    EXPECT_EQ(paradime_list_next(&list, &items[1].node), &items[0].node);
}

TEST_F(ListTest, ContainerOfRecoversTheEnclosingItem)
{
    ASSERT_EQ(paradime_list_append(&list, &items[2].node), PARADIME_OK);

    paradime_list_node_t *node = paradime_list_first(&list);
    Item *item = PARADIME_CONTAINER_OF(node, Item, node);
    EXPECT_EQ(item->value, 30U);
}

TEST_F(ListTest, IterationVisitsEveryNodeInInsertionOrder)
{
    for (auto &item : items) {
        ASSERT_EQ(paradime_list_append(&list, &item.node), PARADIME_OK);
    }

    uint32_t expected = 10U;
    for (paradime_list_node_t *node = paradime_list_first(&list); node != nullptr;
         node = paradime_list_next(&list, node)) {
        EXPECT_EQ(PARADIME_CONTAINER_OF(node, Item, node)->value, expected);
        expected += 10U;
    }
    EXPECT_EQ(expected, 50U);
}

TEST_F(ListTest, RemoveMiddleNodePreservesOrderAndPoisonsNode)
{
    for (auto &item : items) {
        ASSERT_EQ(paradime_list_append(&list, &item.node), PARADIME_OK);
    }

    ASSERT_EQ(paradime_list_remove(&list, &items[1].node), PARADIME_OK);

    EXPECT_EQ(paradime_list_count(&list), 3U);
    EXPECT_EQ(paradime_list_next(&list, &items[0].node), &items[2].node);
    EXPECT_EQ(items[1].node.next, nullptr);
    EXPECT_EQ(items[1].node.previous, nullptr);
}

TEST_F(ListTest, RemovedNodeCanBeAppendedAgain)
{
    ASSERT_EQ(paradime_list_append(&list, &items[0].node), PARADIME_OK);
    ASSERT_EQ(paradime_list_remove(&list, &items[0].node), PARADIME_OK);
    ASSERT_EQ(paradime_list_append(&list, &items[0].node), PARADIME_OK);

    EXPECT_EQ(paradime_list_count(&list), 1U);
    EXPECT_EQ(paradime_list_first(&list), &items[0].node);
}

TEST_F(ListTest, RemovingTheOnlyNodeEmptiesTheList)
{
    ASSERT_EQ(paradime_list_append(&list, &items[0].node), PARADIME_OK);
    ASSERT_EQ(paradime_list_remove(&list, &items[0].node), PARADIME_OK);

    EXPECT_TRUE(paradime_list_is_empty(&list));
    EXPECT_EQ(paradime_list_first(&list), nullptr);
}

TEST(ListContractDeathTest, AppendingAnAlreadyLinkedNodeAsserts)
{
    paradime_list_t list = {};
    ASSERT_EQ(paradime_list_init(&list), PARADIME_OK);
    Item item = {1U, {}};
    ASSERT_EQ(paradime_list_append(&list, &item.node), PARADIME_OK);
    EXPECT_DEATH(paradime_list_append(&list, &item.node), "");
}

TEST(ListContractDeathTest, RemovingAnUnlinkedNodeAsserts)
{
    paradime_list_t list = {};
    ASSERT_EQ(paradime_list_init(&list), PARADIME_OK);
    Item item = {1U, {}};
    EXPECT_DEATH(paradime_list_remove(&list, &item.node), "");
}
