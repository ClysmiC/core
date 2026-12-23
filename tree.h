#include "util/misc.h"

// HMM - The Tree_Builder basically has two different sets of assumptions (and sometimes implementations) depending
//  on if you are "rebuilding" on top of an existing tree or not. This makes it more complicated than it should be.
//  It was done to serve an immediate mode UI library, which usually rebuilds more-or-less the same tree
//  every frame, but still needs to track the controls from last frame that got killed off this frame,
//  so we wanted to keep things around in the tree that we might not have added this frame. Hence, the
//  tree "rebuilding" functionality. I think it might be better to offload this complexity to the Ui
//  library, since most tree building use-cases won't need it. We could probably just make each Ui_Control
//  maintain two copies of all the tree links, and alternate which ones it passes to the tree builder each
//  frame, and the tree builder always builds the tree from scratch.

// TODO - Add unit test? Especially for the "rebuilding" scenario?

// --- Helper to intrusively build trees implemented using embedded singly linked lists. Supports singly and double embedded lists.
//     Requires 0 allocation (since the links are required to be embedded)
//     To build a tree from scratch, make sure that the nodes' link members are set to nullptr
//     To re-build over an existing tree (only permitted if prev_sibling_ref.is_valid):
//      - Passing in a node that is the same as the cursor's next sibling (or if the cursor is null, the parent's first child) will not change any links and advance the cursor.
//      - Otherwise a node with null siblings is treated as an insertion at the cursor.
//      - Otherwise, nodes with non-null siblings will unlink from their siblings and be reinserted at the cursor.

template <typename T>
struct Tree_Builder
{
    T* root;
    T* current_parent;
    T* insert_child_after; // aka "cursor". if null inserts at current_parent.first_child, else inserts after the cursor

    Member_Ref<T, T*> first_child_ref;  // Required
    Member_Ref<T, T*> next_sibling_ref; // Required

    // HMM - If you just want to be able to walk the built tree, this isn't really required.
    //  But we require it because we use it in the building process. (see tree_builder_child_end(..))
    Member_Ref<T, T*> parent_ref;      // Required

    Member_Ref<T, T*> prev_sibling_ref; // Optional (if you maintain siblings as a doubly-linked list)
    Member_Ref<T, T*> last_child_ref;   // Optional (if parent stores pointer to last child)

#if BUILD_DEBUG
    bool is_finished;
#endif

    // ---

    // HMM - The parameter order here is not obvious

    Tree_Builder() = default;

    // @Cleanup... both ctor and init
    Tree_Builder(
        Member_Ref<T, T*> first_child_ref,
        Member_Ref<T, T*> next_sibling_ref,
        Member_Ref<T, T*> parent_ref,
        Member_Ref<T, T*> prev_sibling_ref = member_ref_nil<T, T*>(),
        Member_Ref<T, T*> last_child_ref = member_ref_nil<T, T*>())
    {
        ASSERT(first_child_ref.is_valid);
        ASSERT(next_sibling_ref.is_valid);
        ASSERT(parent_ref.is_valid);

        *this = {};
        this->first_child_ref = first_child_ref;
        this->next_sibling_ref = next_sibling_ref;
        this->parent_ref = parent_ref;
        this->prev_sibling_ref = prev_sibling_ref;
        this->last_child_ref = last_child_ref;
    }
};

template <typename T>
function void
tree_builder_init(
    Tree_Builder<T>* tree_builder,
    Member_Ref<T, T*> first_child_ref,
    Member_Ref<T, T*> next_sibling_ref,
    Member_Ref<T, T*> parent_ref,
    Member_Ref<T, T*> prev_sibling_ref = member_ref_nil<T, T*>(),
    Member_Ref<T, T*> last_child_ref = member_ref_nil<T, T*>())
{
    ASSERT(first_child_ref.is_valid);
    ASSERT(next_sibling_ref.is_valid);
    ASSERT(parent_ref.is_valid);

    *tree_builder = {};
    tree_builder->first_child_ref = first_child_ref;
    tree_builder->next_sibling_ref = next_sibling_ref;
    tree_builder->parent_ref = parent_ref;
    tree_builder->prev_sibling_ref = prev_sibling_ref;
    tree_builder->last_child_ref = last_child_ref;
}

template <typename T>
function void
tree_builder_root_begin(Tree_Builder<T>* builder, T* root)
{
    // HMM - Should we just make tree_builder_root_begin/tree_builder_root_end a branch in tree_builder_child_begin/tree_builder_child_end to make the interface smaller?

    ASSERT(!builder->is_finished);
    ASSERT(builder->root == nullptr);
    ASSERT(builder->current_parent == nullptr);
    ASSERT(builder->insert_child_after == nullptr);

    builder->root = root;
    builder->current_parent = root;
    builder->insert_child_after = nullptr;
}

template <typename T>
function void
tree_builder_root_end(Tree_Builder<T>* builder, bool should_reset_builder=false)
{
    ASSERT(!builder->is_finished);
    ASSERT(builder->current_parent == builder->root);

#if BUILD_DEBUG
    builder->is_finished = true;
#endif


    if (should_reset_builder)
    {
        // NOTE - Only needed if you want to re-use the same Tree_Builder for a new tree
        tree_builder_init(
            builder,
            builder->first_child_ref,
            builder->next_sibling_ref,
            builder->parent_ref,
            builder->prev_sibling_ref
        );
    }
}

template <typename T>
function void
tree_builder_child_begin(Tree_Builder<T>* builder, T* child)
{
    T* prev_before_insert = builder->prev_sibling_ref.is_valid ? *member_ptr(child, builder->prev_sibling_ref) : nullptr;
    T* next_before_insert = *member_ptr(child, builder->next_sibling_ref);

    // ---Verify inputs

    bool is_rebuilding = *member_ptr(child, builder->parent_ref);
    if (is_rebuilding)
    {
        ASSERT(*member_ptr(child, builder->parent_ref) == builder->current_parent);
        ASSERT(builder->prev_sibling_ref.is_valid); // Rebuilding over an existing tree requires prev pointers to fix up links as needed
    }
    else
    {
        ASSERT(*member_ptr(child, builder->first_child_ref) == nullptr);
        ASSERT(next_before_insert == nullptr);
        ASSERT(*member_ptr(child, builder->parent_ref) == nullptr);
        ASSERT(prev_before_insert == nullptr); // NOTE - Skips is_valid because we already set this var to null if the member is invalid
        ASSERT(IMPLIES(builder->last_child_ref.is_valid, *member_ptr(child, builder->last_child_ref) == nullptr));
    }


    // --- Link to our parent

    T* parent = builder->current_parent;
    *member_ptr(child, builder->parent_ref) = parent;

    // --- Compute who our siblings should be

    T* next_after_insert = nullptr;
    T* prev_after_insert = builder->insert_child_after;

    if (is_rebuilding)
    {
        if (prev_after_insert == prev_before_insert)
        {
            // We are staying in the same place

            next_after_insert = *member_ptr(child, builder->next_sibling_ref);
        }
        else if (!prev_after_insert)
        {
            // We are moving to the head

            next_after_insert = *member_ptr(parent, builder->first_child_ref);
        }
        else
        {
            // We are moving somewhere else

            next_after_insert = *member_ptr(prev_after_insert, builder->next_sibling_ref);
        }
    }
    else
    {
        if (!prev_after_insert)
        {
            // We are being inserted into the head

            next_after_insert = *member_ptr(parent, builder->first_child_ref);
        }
        else
        {
            // We are being inserted somewhere else

            next_after_insert = *member_ptr(prev_after_insert, builder->next_sibling_ref);
        }
    }

    // --- Unlink from the old siblings

    if (is_rebuilding)
    {
        ASSERT(IFF(prev_before_insert == prev_after_insert,
                   next_before_insert == next_after_insert));

        if (prev_before_insert != prev_after_insert)
        {
            // We moved somewhere

            if (prev_before_insert)
            {
                *member_ptr(prev_before_insert, builder->next_sibling_ref) = next_before_insert;
            }
            else
            {
                // We moved to be at the head. (Only unlinking for now.)

                ASSERT(*member_ptr(parent, builder->first_child_ref) == child);
                *member_ptr(parent, builder->first_child_ref) = next_before_insert;
            }

            if (next_before_insert)
            {
                *member_ptr(next_before_insert, builder->prev_sibling_ref) = prev_before_insert;
            }
            else if (builder->last_child_ref.is_valid)
            {
                // We moved to be at the tail. (Only unlinking for now.)

                ASSERT(*member_ptr(parent, builder->last_child_ref) == child);
                *member_ptr(parent, builder->last_child_ref) = prev_before_insert;
            }
        }
    }


    // --- Relink to the new siblings

    *member_ptr(child, builder->next_sibling_ref) = next_after_insert;
    if (prev_after_insert)
    {
        *member_ptr(prev_after_insert, builder->next_sibling_ref) = child;
    }

    if (builder->prev_sibling_ref.is_valid)
    {
        *member_ptr(child, builder->prev_sibling_ref) = prev_after_insert;
        if (next_after_insert)
        {
            *member_ptr(next_after_insert, builder->prev_sibling_ref) = child;
        }
    }

    // --- Link parent to us

    if (prev_after_insert == nullptr)
    {
        *member_ptr(parent, builder->first_child_ref) = child;
    }

    if (builder->last_child_ref.is_valid &&
        next_after_insert == nullptr)
    {
        *member_ptr(parent, builder->last_child_ref) = child;
    }

    // --- Update builder

    builder->insert_child_after = nullptr;
    builder->current_parent = child;
}

template <typename T>
function void
tree_builder_child_end(Tree_Builder<T>* builder)
{
    ASSERT(builder->current_parent != builder->root); // Should you be calling tree_builder_root_end instead?

    builder->insert_child_after = builder->current_parent;
    builder->current_parent = *member_ptr(builder->current_parent, builder->parent_ref);
}

template <typename T>
function void
tree_builder_child_leaf(Tree_Builder<T>* builder, T* child)
{
    tree_builder_child_begin(builder, child);
    tree_builder_child_end(builder);
}

template <typename T>
function void
tree_builder_cursor_set_after(Tree_Builder<T>* builder, T* insert_child_after)
{
    // NOTE - passing nullptr for insert_child_after makes the next inserted
    //  item become the head of the list

    builder->insert_child_after = insert_child_after;
}
