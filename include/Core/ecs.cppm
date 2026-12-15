module;
#include <entt/entt.hpp>
#include <memory>
#include <type_traits>

export module Trinex.Core.ECS;

export namespace Trinex::ECS
{
	// Entity types

	using Entity         = entt::entity;
	using EntityTraits   = entt::entt_traits<Entity>;
	using EntityId       = EntityTraits::entity_type;
	using EntityVersion  = EntityTraits::version_type;
	using Null           = entt::null_t;
	using Tombstone      = entt::tombstone_t;
	using DeletionPolicy = entt::deletion_policy;

	using entt::null;
	using entt::tombstone;

	// Entity utilities

	using entt::to_entity;
	using entt::to_integral;
	using entt::to_version;

	// Traits

	template<typename Type>
	using BasicEntityTraits = entt::basic_entt_traits<Type>;

	template<typename Type, typename EntityType = Entity>
	using ComponentTraits = entt::component_traits<Type, EntityType>;

	// Registry

	using Registry = entt::registry;

	template<typename EntityType = Entity, typename Allocator = std::allocator<EntityType>>
	using BasicRegistry = entt::basic_registry<EntityType, Allocator>;

	// Sparse set

	using SparseSet = entt::sparse_set;

	template<typename EntityType = Entity, typename Allocator = std::allocator<EntityType>>
	using BasicSparseSet = entt::basic_sparse_set<EntityType, Allocator>;

	// Component storage

	template<typename Type>
	using Storage = entt::storage<Type>;

	template<typename Type, typename EntityType = Entity, typename Allocator = std::allocator<Type>>
	using BasicStorage = entt::basic_storage<Type, EntityType, Allocator>;

	template<typename Type, typename EntityType = Entity, typename Allocator = std::allocator<Type>>
	using StorageType = entt::storage_type_t<Type, EntityType, Allocator>;

	template<typename Type, typename EntityType = Entity, typename Allocator = std::allocator<std::remove_const_t<Type>>>
	using StorageFor = entt::storage_for_t<Type, EntityType, Allocator>;

	// Component filters

	template<typename... Types>
	using Get = entt::get_t<Types...>;

	template<typename... Types>
	using Exclude = entt::exclude_t<Types...>;

	template<typename... Types>
	using Owned = entt::owned_t<Types...>;

	using entt::exclude;
	using entt::get;
	using entt::owned;

	// Views

	template<typename Get, typename Exclude = ECS::Exclude<>>
	using View = entt::view<Get, Exclude>;

	template<typename Get, typename Exclude>
	using BasicView = entt::basic_view<Get, Exclude>;

	using RuntimeView      = entt::runtime_view;
	using ConstRuntimeView = entt::const_runtime_view;

	template<typename Type, typename Allocator = std::allocator<Type*>>
	using BasicRuntimeView = entt::basic_runtime_view<Type, Allocator>;

	// Groups

	template<typename Owned, typename Get = ECS::Get<>, typename Exclude = ECS::Exclude<>>
	using Group = entt::group<Owned, Get, Exclude>;

	template<typename Owned, typename Get, typename Exclude>
	using BasicGroup = entt::basic_group<Owned, Get, Exclude>;

	// Entity handles

	using Handle      = entt::handle;
	using ConstHandle = entt::const_handle;

	template<typename... Types>
	using HandleView = entt::handle_view<Types...>;

	template<typename... Types>
	using ConstHandleView = entt::const_handle_view<Types...>;

	template<typename RegistryType, typename... Types>
	using BasicHandle = entt::basic_handle<RegistryType, Types...>;

	// Reactive storage and signals

	using Reactive = entt::reactive;

	template<typename Type>
	using ReactiveMixin = entt::reactive_mixin<Type>;

	template<typename Type>
	using SignalMixin = entt::sigh_mixin<Type>;

	template<typename StorageType, typename RegistryType>
	using BasicReactiveMixin = entt::basic_reactive_mixin<StorageType, RegistryType>;

	template<typename StorageType, typename RegistryType>
	using BasicSignalMixin = entt::basic_sigh_mixin<StorageType, RegistryType>;

	// Organizer

	using Organizer = entt::organizer;

	template<typename RegistryType>
	using BasicOrganizer = entt::basic_organizer<RegistryType>;

	// Serialization

	using Snapshot         = entt::snapshot;
	using SnapshotLoader   = entt::snapshot_loader;
	using ContinuousLoader = entt::continuous_loader;

	template<typename RegistryType>
	using BasicSnapshot = entt::basic_snapshot<RegistryType>;

	template<typename RegistryType>
	using BasicSnapshotLoader = entt::basic_snapshot_loader<RegistryType>;

	template<typename RegistryType>
	using BasicContinuousLoader = entt::basic_continuous_loader<RegistryType>;

	// Helpers

	using entt::as_group;
	using entt::as_view;
	using entt::invoke;
	using entt::sigh_helper;

} // namespace Trinex::ECS
