#pragma once

// --- Defer macro
// Courtesy of https://www.gingerbill.org/article/2015/08/19/defer-in-cpp/

template <typename F>
struct defer_
{
    F f;
    defer_(F f) : f(f) {}
    ~defer_() { f(); }
};

template <typename F>
defer_<F> defer_func_(F f)
{
    return defer_<F>(f);
}
#define Defer__1(x, y) x##y
#define Defer__2(x, y) Defer__1(x, y)
#define Defer__3(x) Defer__2(x, __COUNTER__)
#define Defer(code) auto Defer__3(_defer_) = defer_func_([&](){code;})



// --- Ranked score

struct Ranked_Score
{
    void* scoree;
    int score_count;
    i32 score[16];
};

function Ranked_Score
ranked_score_best(Ranked_Score incumbent, Ranked_Score challenger)
{
    ASSERT(challenger.scoree);

    Ranked_Score result;
    if (!incumbent.scoree)
    {
        result = challenger;
    }
    else
    {
        ASSERT(incumbent.score_count == challenger.score_count);
        ASSERT(challenger.score_count < ARRAY_LEN(challenger.score));

        result = incumbent;

        for (int i_score = 0; i_score < ARRAY_LEN(challenger.score); i_score++)
        {
            // TODO - Option to prefer high scores or low scores. Expose this option per score?

            if (challenger.score[i_score] < incumbent.score[i_score])
            {
                result = challenger;
                break;
            }
            else if (challenger.score[i_score] > incumbent.score[i_score])
            {
                result = incumbent;
                break;
            }
            else
            {
                // Tied. Go to the next score!
            }
        }
    }

    return result;
}

// --- Less sucky version of the C++ "pointer-to-member" feature

template <typename T_STRUCT, typename T_MEMBER>
struct Member_Ref
{
    int byte_offset;
    bool is_valid; // NOTE - Useful for ZII, Since 0 byte offset is equivalent to the first member. Worth the extra memory/branching.

    Member_Ref() = default;
    Member_Ref(int byte_offset)
    {
        this->byte_offset = byte_offset;
        if (byte_offset >= 0)
        {
            this->is_valid = true;
        }
    }
};

#define MakeMemberRef(TYPE, MEMBER_TYPE, MEMBER_NAME) (Member_Ref<TYPE, MEMBER_TYPE>(offsetof(TYPE, MEMBER_NAME)))

template <typename T_STRUCT, typename T_MEMBER>
function Member_Ref<T_STRUCT, T_MEMBER>
member_ref_nil()
{
    Member_Ref<T_STRUCT, T_MEMBER> result = {};
    return result;
}

template <typename T_STRUCT, typename T_MEMBER>
function T_MEMBER*
member_ptr(T_STRUCT* instance, Member_Ref<T_STRUCT, T_MEMBER> member_ref)
{
    T_MEMBER* result = nullptr;
    if (member_ref.is_valid)
    {
        result = (T_MEMBER*)((u8*)instance + member_ref.byte_offset);
    }

    return result;
}
