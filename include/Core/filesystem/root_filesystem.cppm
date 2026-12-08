export module Trinex.Core.FileSystem:RootFS;
export import :FS;

export namespace Trinex::VFS
{
	class trinex_api RootFS : public FileSystem
	{
	public:
		struct Greater
		{
			using is_transparent = void;
			bool operator()(StringView lhs, StringView rhs) const { return lhs > rhs; }
		};

		using FileSystems = FlatMap<String, Ref<FileSystem>, Greater>;

	private:
		FileSystems m_file_systems;

	public:
		Ref<File> open(PathView path, AccessFlags flags = AccessFlags::Read) override;
		Ref<Blob> map(PathView path, AccessFlags flags = AccessFlags::Read, usize offset = 0, usize size = ~usize(0)) override;

		bool stat(PathView path, FileStat& out) const override;
		bool create_directory(PathView path) override;
		bool remove(PathView path) override;
		bool copy(PathView src, PathView dst) override;
		bool move(PathView src, PathView dst) override;
		bool walk(PathView path, const WalkCallback& callback, WalkFlags flags = WalkFlags::Default) const override;
		using FileSystem::walk;

		bool mount(PathView point, PathView path);
		bool mount(PathView point, Ref<FileSystem> system);
		bool unmount(PathView point);

		FileSystem* resolve(PathView& path) const;
	};
} // namespace Trinex::VFS

export namespace Trinex
{
	trinex_api VFS::RootFS* rootfs();
}
