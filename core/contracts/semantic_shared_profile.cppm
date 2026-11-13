// Module purpose: This module provides an optional-like value wrapper for model-local interned ABI and machine
// profiles. It preserves copy-on-write value semantics while allowing compact tables to retain one shared payload.
export module recode.core.contracts.semantic_shared_profile;

import std;

export namespace recode::core::contracts {

/// Shares immutable profile values while preserving the previous std::optional-like API.
/// Mutable access detaches shared data so one manifest cannot change another manifest's profile.
/// @tparam Profile ABI or machine-effect profile with value equality.
export template <typename Profile>
class SemanticSharedProfile final {
public:
    /// Creates an absent profile.
    SemanticSharedProfile() = default;

    /// Retains a payload selected by a model-local content interner.
    /// @param value Shared immutable profile payload.
    explicit SemanticSharedProfile(std::shared_ptr<Profile> value) : value_{std::move(value)} {}

    /// Copies an independent profile payload.
    /// @param profile Exact profile value to retain.
    SemanticSharedProfile(const Profile& profile) : value_{std::make_shared<Profile>(profile)} {}

    /// Moves an independent profile payload.
    /// @param profile Exact profile value to retain.
    SemanticSharedProfile(Profile&& profile) : value_{std::make_shared<Profile>(std::move(profile))} {}

    /// Reports whether the optional profile is present.
    [[nodiscard]] bool has_value() const noexcept { return static_cast<bool>(value_); }

    /// Retains optional's contextual truth test.
    [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }

    /// Reads the profile without detaching shared storage.
    [[nodiscard]] const Profile& operator*() const noexcept { return *value_; }

    /// Reads the profile through a pointer without detaching shared storage.
    [[nodiscard]] const Profile* operator->() const noexcept { return value_.get(); }

    /// Detaches before exposing mutable profile access.
    [[nodiscard]] Profile& operator*() {
        detach_for_mutation();
        return *value_;
    }

    /// Detaches before exposing mutable profile access.
    [[nodiscard]] Profile* operator->() {
        detach_for_mutation();
        return value_.get();
    }

    /// Returns the profile or throws std::bad_optional_access.
    [[nodiscard]] const Profile& value() const {
        if (!value_)
            throw std::bad_optional_access{};
        return *value_;
    }

    /// Returns mutable profile data after copy-on-write detachment.
    [[nodiscard]] Profile& value() {
        if (!value_)
            throw std::bad_optional_access{};
        detach_for_mutation();
        return *value_;
    }

    /// Returns a shared payload handle for compact owning tables.
    [[nodiscard]] std::shared_ptr<Profile> shared_value() const noexcept { return value_; }

    /// Releases this wrapper's shared profile reference.
    void reset() noexcept { value_.reset(); }

    /// Replaces the current value with a newly constructed profile.
    template <typename... Arguments>
    Profile& emplace(Arguments&&... arguments) {
        value_ = std::make_shared<Profile>(std::forward<Arguments>(arguments)...);
        return *value_;
    }

    /// Assigns an independently copied profile.
    SemanticSharedProfile& operator=(const Profile& profile) {
        value_ = std::make_shared<Profile>(profile);
        return *this;
    }

    /// Assigns an independently moved profile.
    SemanticSharedProfile& operator=(Profile&& profile) {
        value_ = std::make_shared<Profile>(std::move(profile));
        return *this;
    }

    /// Assigns a profile selected by an interner.
    SemanticSharedProfile& operator=(std::shared_ptr<Profile> value) noexcept {
        value_ = std::move(value);
        return *this;
    }

    /// Assigns an optional profile value.
    SemanticSharedProfile& operator=(std::optional<Profile> profile) {
        if (profile)
            value_ = std::make_shared<Profile>(std::move(*profile));
        else
            value_.reset();
        return *this;
    }

    /// Clears the optional profile.
    SemanticSharedProfile& operator=(std::nullopt_t) noexcept {
        reset();
        return *this;
    }

    /// Compares profile values rather than process-local pointer identity.
    friend bool operator==(const SemanticSharedProfile& left, const SemanticSharedProfile& right) {
        if (left.value_ == right.value_)
            return true;
        return left.value_ && right.value_ && *left.value_ == *right.value_;
    }

    /// Preserves value comparison with the former optional profile surface.
    friend bool operator==(const SemanticSharedProfile& left, const std::optional<Profile>& right) {
        if (static_cast<bool>(left.value_) != right.has_value())
            return false;
        return !left.value_ || *left.value_ == *right;
    }

    /// Preserves symmetric value comparison with the former optional profile surface.
    friend bool operator==(const std::optional<Profile>& left, const SemanticSharedProfile& right) {
        return right == left;
    }

private:
    /// Clones only when mutable access would otherwise change another wrapper's value.
    void detach_for_mutation() {
        if (value_ && value_.use_count() != 1)
            value_ = std::make_shared<Profile>(*value_);
    }

    /// Shared profile payload; published model access is immutable.
    std::shared_ptr<Profile> value_;
};

} // namespace recode::core::contracts
