/// @file kmx/telemetry/agent.hpp
/// @brief KMX Telemetry Library
/// @copyright Copyright (C) 2026 - present KMX Systems. All rights reserved.
#pragma once
#ifndef PCH
    #include <cstdint>
    #include <format>
    #include <initializer_list>
    #include <optional>
    #include <source_location>
    #include <span>
    #include <string>
    #include <string_view>
#endif

namespace kmx::telemetry
{
    /// @brief Opaque context identifier.
    enum class context_id : uint16_t
    {
        invalid = 0
    };

    /// @brief Opaque metric identifier.
    enum class metric_id : uint16_t
    {
        invalid = 0
    };

    /// @brief Check if a context identifier is valid.
    /// @param id Context identifier.
    /// @return True if valid.
    [[nodiscard]] constexpr bool is_valid(const context_id id) noexcept
    {
        return id != context_id::invalid;
    }

    /// @brief Check if a metric identifier is valid.
    /// @param id Metric identifier.
    /// @return True if valid.
    [[nodiscard]] constexpr bool is_valid(const metric_id id) noexcept
    {
        return id != metric_id::invalid;
    }

    /// @brief Log severity.
    enum class level : uint8_t
    {
        fatal,
        error,
        warn,
        info,
        debug,
        trace
    };

    /// @brief Convert a log level to string.
    /// @param lvl Log level.
    /// @return String representation.
    [[nodiscard]] constexpr std::string_view to_string(const level lvl) noexcept
    {
        constexpr std::array<std::string_view, 6> texts {"fatal", "error", "warn", "info", "debug", "trace"};

        const auto index = static_cast<std::uint8_t>(lvl);
        return index < texts.size() ? texts[index] : "unknown";
    }

    /// @brief Parse a log level from string.
    /// @param text String representation.
    /// @return Parsed level, or empty if unknown.
    [[nodiscard]] std::optional<level> parse_level(const std::string_view text) noexcept;

    /// @brief Concept to ensure pointers passed to bind() are arithmetic or enum.
    template <typename T>
    concept bindable = std::is_arithmetic_v<T> || std::is_enum_v<T>;

    /// @brief Telemetry agent entry point.
    /// @details
    /// This API supports an "interned" telemetry model to support ultra-low latencies.
    /// - Cold path (first call): a new log/metric site is registered with its static metadata
    ///   (format string, file/line, type descriptors) and assigned a unique event id.
    /// - Hot path (subsequent calls): only the event id and dynamic arguments are serialized.
    /// - Server side: a dictionary maps event id to metadata for reconstruction.
    class agent
    {
    public:
        /// @brief Builder for defining a context tree and binding metrics.
        struct context_builder
        {
            agent* engine;
            context_id current_context_id;

            /// @brief Access current context id.
            constexpr context_id id() const noexcept { return current_context_id; }

            /// @brief Create a subgroup and return its builder.
            /// @param name Subcontext name.
            /// @return Builder for the subgroup.
            [[nodiscard]] context_builder group(const std::string_view name) noexcept;

            /// @brief Create a subgroup and return its builder.
            /// @param name Subcontext name.
            /// @param out_id Optional pointer to receive the new context id.
            /// @return Builder for the subgroup.
            [[nodiscard]] context_builder group(const std::string_view name, context_id* out_id) noexcept;

            /// @brief Bind a metric to this context.
            /// @param name Metric name.
            /// @param ptr Pointer to a live value (must remain valid until context is destroyed).
            /// @note The string_view is not retained; pass a stable name for the duration of the call.
            /// @param out_id Optional pointer to receive the metric id.
            /// @return Builder for chaining.
            template <bindable T>
            [[nodiscard]] context_builder bind(const std::string_view name, T* const ptr, metric_id* out_id = nullptr) noexcept;

            /// @brief Bind a const metric to this context.
            /// @param name Metric name.
            /// @param ptr Pointer to a live value (must remain valid until context is destroyed).
            /// @note The string_view is not retained; pass a stable name for the duration of the call.
            /// @param out_id Optional pointer to receive the metric id.
            /// @return Builder for chaining.
            template <bindable T>
            [[nodiscard]] context_builder bind(const std::string_view name, const T* const ptr, metric_id* out_id = nullptr) noexcept;
        };

        agent() = default;
        agent(const agent&) = delete;
        agent& operator=(const agent&) = delete;
        agent(agent&&) = delete;
        agent& operator=(agent&&) = delete;
        ~agent() = default;

        /// @brief Entry point to define a tree or a single context.
        /// @param name Context name.
        /// @return Builder for adding subgroups and metrics.
        [[nodiscard]] context_builder create_context(const std::string_view name);

        /// @brief Destroy a context tree.
        /// @param root Root context to destroy.
        void destroy_context(const context_id root) noexcept;

        /// @brief Capture a specific bound metric.
        /// @param id Metric identifier.
        void capture(const metric_id id) noexcept;

        /// @brief Capture all metrics bound directly to this context.
        /// @param id Context identifier.
        void capture(const context_id id) noexcept;

        /// @brief Capture an entire context tree.
        /// @param root Root context identifier.
        void capture_tree(const context_id root) noexcept;

        /// @brief Capture multiple metric identifiers.
        /// @param ids Metric identifiers.
        template <typename... ids_t>
        void capture_bulk(const ids_t... ids) noexcept
        {
            (capture(ids), ...);
        }

        /// @brief Capture multiple metric identifiers.
        /// @param ids Metric identifiers.
        void capture_bulk(const std::initializer_list<metric_id> ids) noexcept
        {
            for (const auto id: ids)
                capture(id);
        }

        /// @brief Capture multiple metric identifiers.
        /// @param ids Metric identifiers.
        void capture_bulk(const std::span<const metric_id> ids) noexcept
        {
            for (const auto id: ids)
                capture(id);
        }

        /// @brief Emit a log message for a context.
        /// @param lvl Log level.
        /// @param context Context identifier.
        /// @param loc Source location for the log call.
        /// @param fmt Format string.
        /// @param args Format arguments.
        /// @note Thread-safety is implementation-defined; prefer external synchronization if needed.
        template <typename... args_t>
        void log(const level lvl, const context_id context, const std::source_location loc, std::format_string<args_t...> fmt,
                 args_t&&... args) noexcept;
    };
}
