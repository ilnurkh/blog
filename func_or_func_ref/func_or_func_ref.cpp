#include <functional>

#include <type_traits>

template <class... R>
struct TTypeList;

namespace NTL {
    template <unsigned N, typename TL>
    struct TGetImpl {
        using type = typename TGetImpl<N - 1, typename TL::TTail>::type;
    };

    template <typename TL>
    struct TGetImpl<0u, TL> {
        using type = typename TL::THead;
    };
} // namespace NTL

template <>
struct TTypeList<> {
    static constexpr size_t Length = 0;

    template <class>
    using THave = std::false_type;

    template <template <class> class P>
    struct TSelectBy {
        using type = TTypeList<>;
    };
};

using TNone = TTypeList<>;

template <class H, class... R>
struct TTypeList<H, R...> {
    using THead = H;
    using TTail = TTypeList<R...>;

    static constexpr size_t Length = 1 + sizeof...(R);

    template <unsigned N>
    using TGet = typename ::NTL::TGetImpl<N, TTypeList<H, R...>>::type;

    template <template <class> class P>
    struct TSelectBy {
        using type = std::conditional_t<P<THead>::value, THead, typename TTail::template TSelectBy<P>::type>;
    };
};

// FIXME: temporary to check overall build
template <class T>
struct TTypeList<T, TNone>: public TTypeList<T> {
};

using TCommonSignedInts = TTypeList<signed char, signed short, signed int, signed long, signed long long>;
using TCommonUnsignedInts = TTypeList<unsigned char, unsigned short, unsigned int, unsigned long, unsigned long long, bool>;
using TFloats = TTypeList<float, double, long double>;

namespace NTL {
    template <class T1, class T2, class... TL>
    struct TConcat;

    template <class... R1, class... R2>
    struct TConcat<TTypeList<R1...>, TTypeList<R2...>> {
        using type = TTypeList<R1..., R2...>;
    };

    template <class... R1, class... R2, class... TL>
    struct TConcat<TTypeList<R1...>, TTypeList<R2...>, TL...> {
        using type = typename TConcat<TTypeList<R1..., R2...>, TL...>::type;
    };

    template <class TResult, class T, class... Ts>
    struct TUniqueImpl;

    template <class TResult, class T>
    struct TUniqueImpl<TResult, T> {
        using type = std::conditional_t<TResult::template THave<T>::value, TResult, typename NTL::TConcat<TResult, TTypeList<T>>::type>;
    };

    template <class TResult, class T, class... Ts>
    struct TUniqueImpl {
        using type = std::conditional_t<TResult::template THave<T>::value,
                                        typename TUniqueImpl<TResult, Ts...>::type,
                                        typename TUniqueImpl<typename NTL::TConcat<TResult, TTypeList<T>>::type, Ts...>::type>;
    };

    template <class... Ts>
    struct TUnique;

    template <class... Ts>
    struct TUnique<TTypeList<Ts...>> {
        using type = typename TUniqueImpl<TTypeList<>, Ts...>::type;
    };

    template <bool isSigned, class T, class TS, class TU>
    struct TTypeSelectorBase {
        using TSignedInts = typename TConcat<TTypeList<T>, TS>::type;
        using TUnsignedInts = TU;
    };

    template <class T, class TS, class TU>
    struct TTypeSelectorBase<false, T, TS, TU> {
        using TSignedInts = TS;
        using TUnsignedInts = typename TConcat<TTypeList<T>, TU>::type;
    };

    template <class T, class TS, class TU>
    struct TTypeSelector: public TTypeSelectorBase<((T)(-1) < 0), T, TS, TU> {
    };

    using T1 = TTypeSelector<char, TCommonSignedInts, TCommonUnsignedInts>;
    using T2 = TTypeSelector<wchar_t, T1::TSignedInts, T1::TUnsignedInts>;
} // namespace NTL

template <class... Ts>
using TUniqueTypeList = typename NTL::TUniqueImpl<TTypeList<>, Ts...>::type;

using TSignedInts = NTL::T2::TSignedInts;
using TUnsignedInts = NTL::T2::TUnsignedInts;

namespace NPrivate {
    template <class F>
    struct TRemoveClassImpl {
        using TSignature = F;
    };

#define Y_EMPTY_REF_QUALIFIER
#define Y_FOR_EACH_REF_QUALIFIERS_COMBINATION(XX) \
    XX(Y_EMPTY_REF_QUALIFIER)                     \
    XX(&)                                         \
    XX(&&)                                        \
    XX(const)                                     \
    XX(const&)                                    \
    XX(const&&)

#define Y_DECLARE_REMOVE_CLASS_IMPL(qualifiers)             \
    template <typename C, typename R, typename... Args>     \
    struct TRemoveClassImpl<R (C::*)(Args...) qualifiers> { \
        typedef R TSignature(Args...);                      \
    };

    Y_FOR_EACH_REF_QUALIFIERS_COMBINATION(Y_DECLARE_REMOVE_CLASS_IMPL)
#undef Y_DECLARE_REMOVE_CLASS_IMPL

    template <class T>
    struct TRemoveNoExceptImpl {
        using Type = T;
    };

    template <typename R, typename... Args>
    struct TRemoveNoExceptImpl<R(Args...) noexcept> {
        using Type = R(Args...);
    };

#define Y_DECLARE_REMOVE_NOEXCEPT_IMPL(qualifiers)                      \
    template <typename R, typename C, typename... Args>                 \
    struct TRemoveNoExceptImpl<R (C::*)(Args...) qualifiers noexcept> { \
        using Type = R (C::*)(Args...);                                 \
    };

    Y_FOR_EACH_REF_QUALIFIERS_COMBINATION(Y_DECLARE_REMOVE_NOEXCEPT_IMPL)
#undef Y_DECLARE_REMOVE_NOEXCEPT_IMPL

#undef Y_FOR_EACH_REF_QUALIFIERS_COMBINATION
#undef Y_EMPTY_REF_QUALIFIER

    template <class T>
    using TRemoveNoExcept = typename TRemoveNoExceptImpl<T>::Type;

    template <class F>
    using TRemoveClass = typename TRemoveClassImpl<TRemoveNoExcept<F>>::TSignature;

    template <class C>
    struct TFuncInfo {
        using TSignature = TRemoveClass<decltype(&C::operator())>;
    };

    template <class R, typename... Args>
    struct TFuncInfo<R(Args...)> {
        typedef R TSignature(Args...);
    };
} // namespace NPrivate

template <class C>
using TFunctionSignature = typename ::NPrivate::TFuncInfo<::NPrivate::TRemoveClass<std::remove_reference_t<std::remove_pointer_t<C>>>>::TSignature;

template <typename F>
struct TCallableTraits: public TCallableTraits<TFunctionSignature<F>> {
};

template <typename R, typename... Args>
struct TCallableTraits<R(Args...)> {
    using TResult = R;
    using TArgs = TTypeList<Args...>;
    typedef R TSignature(Args...);
};

template <typename C>
using TFunctionResult = typename TCallableTraits<C>::TResult;

template <typename C>
using TFunctionArgs = typename TCallableTraits<C>::TArgs;

template <typename C, size_t N>
struct TFunctionArgImpl {
    using TArgs = TFunctionArgs<C>;
    using TResult = typename TArgs::template TGet<N>;
};

template <typename C, size_t N>
using TFunctionArg = typename TFunctionArgImpl<C, N>::TResult;

namespace NPrivate {

    template <typename Signature>
    struct TIsNoexcept;

    template <typename Ret, typename... Args>
    struct TIsNoexcept<Ret(Args...)> {
        static constexpr bool Value = false;
    };

    template <typename Ret, typename... Args>
    struct TIsNoexcept<Ret(Args...) noexcept> {
        static constexpr bool Value = true;
    };

} // namespace NPrivate

template <typename Signature, bool IsNoexcept = NPrivate::TIsNoexcept<Signature>::Value>
class TFunctionRef;

template <typename Ret, typename... Args, bool IsNoexcept>
class TFunctionRef<Ret(Args...) noexcept(IsNoexcept), IsNoexcept> {
public:
    using TSignature = Ret(Args...) noexcept(IsNoexcept);

private:
    union TErasedCallable {
        const void* Functor;
        void (*Function)();
    };
    using TProxy = Ret (*)(TErasedCallable callable, Args...);

    // Making this a lambda inside TFunctionRef ctor caused:
    // "error: cannot compile this forwarded non-trivially copyable parameter yet"
    // on clang-win-i686-release.
    //
    // Using correct noexcept specifiers here (noexcept(IsNoexcept)) caused miscompilation on clang:
    // https://github.com/llvm/llvm-project/issues/55280.
    template <typename Functor>
    static Ret InvokeErasedFunctor(TErasedCallable callable, Args... args) {
        auto& ref = *static_cast<const std::remove_reference_t<Functor>*>(callable.Functor);
        return static_cast<Ret>(std::invoke(ref, std::forward<Args>(args)...));
    }

    template <typename Function>
    static Ret InvokeErasedFunction(TErasedCallable callable, Args... args) {
        auto* function = reinterpret_cast<Function*>(callable.Function);
        return static_cast<Ret>(std::invoke(function, std::forward<Args>(args)...));
    }

    template <class F>
    static constexpr bool IsInvocableUsing = std::conditional_t<
        IsNoexcept,
        std::is_nothrow_invocable_r<Ret, F, Args...>,
        std::is_invocable_r<Ret, F, Args...>>::value;

    // clang-format off
    template <class Callable>
    static constexpr bool IsSuitableFunctor =
        IsInvocableUsing<Callable>
        && !std::is_function_v<Callable>
        && !std::is_same_v<std::remove_cvref_t<Callable>, TFunctionRef>;

    template <class Callable>
    static constexpr bool IsSuitableFunction =
        IsInvocableUsing<Callable>
        && std::is_function_v<Callable>;
    // clang-format on

public:
    // Function ref should not be default constructible.
    // While the function ref can have empty state (for example, Proxy_ == nullptr),
    // It does not make sense in common usage cases.
    TFunctionRef() = delete;

    // Construct function ref from a functor.
    template <typename Functor, typename = std::enable_if_t<IsSuitableFunctor<Functor>>>
    TFunctionRef(Functor&& functor) noexcept
        : Callable_{
              .Functor = std::addressof(functor),
          }
        , Proxy_{InvokeErasedFunctor<Functor>}
    {
    }

    // Construct function ref from a function pointer.
    template <typename Function, typename = std::enable_if_t<IsSuitableFunction<Function>>>
    TFunctionRef(Function* function) noexcept
        : Callable_{
              .Function = reinterpret_cast<void (*)()>(function),
          }
        , Proxy_{InvokeErasedFunction<Function>}
    {
    }

    // Copy ctors & assignment.
    // Just copy pointers.
    TFunctionRef(const TFunctionRef& rhs) noexcept = default;
    TFunctionRef& operator=(const TFunctionRef& rhs) noexcept = default;

    Ret operator()(Args... args) const noexcept(IsNoexcept) {
        return Proxy_(Callable_, std::forward<Args>(args)...);
    }

private:
    TErasedCallable Callable_;
    TProxy Proxy_ = nullptr;
};

namespace NPrivate {

    template <typename Callable, typename Signature = typename TCallableTraits<Callable>::TSignature>
    struct TIsNothrowInvocable;

    template <typename Callable, typename Ret, typename... Args>
    struct TIsNothrowInvocable<Callable, Ret(Args...)> {
        static constexpr bool IsNoexcept = std::is_nothrow_invocable_r_v<Ret, Callable, Args...>;
        using TSignature = Ret(Args...) noexcept(IsNoexcept);
    };

    template <typename Callable>
    struct TCallableTraitsWithNoexcept {
        using TSignature = typename TIsNothrowInvocable<Callable>::TSignature;
    };

} // namespace NPrivate

template <typename Callable>
TFunctionRef(Callable&&) -> TFunctionRef<typename NPrivate::TCallableTraitsWithNoexcept<Callable>::TSignature>;

template <typename Function>
TFunctionRef(Function*) -> TFunctionRef<Function>;


void ExternalRef(const TFunctionRef<void(void)>& x) noexcept  __attribute__((optnone)) {}

void CallExternalRef() {
    // int x = 0;
    ExternalRef([]() {

    });
}

void External(const std::function<void(void)>& x)  noexcept __attribute__((optnone)) {}

void CallExternal() {
    External([]() {});
}

#include <chrono>
#include <iostream>

int main() __attribute__((optnone)) {
    {
        const auto start = std::chrono::system_clock::now();
        for(size_t i = 0; i < 1'000'000'000; ++i) {
            CallExternal();
        }
        auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - start);
        std::cout << "std::function: " << milliseconds.count() << std::endl;
    }
    {
        const auto start = std::chrono::system_clock::now();
        for(size_t i = 0; i < 1'000'000'000; ++i) {
            CallExternalRef();
        }
        auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - start);
        std::cout << "TFunctionRef: " << milliseconds.count() << std::endl;
    }
    return 0;
}
