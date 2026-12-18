export module Trinex.Core.FileSystem:FS;
export import Trinex.Core.RefCounted;
export import Trinex.Core.Types.Path;
export import :Types;
export import :File;
export import :Watcher;

namespace Trinex::VFS
{
	class trinex_api FileSystem : public RefCounted
	{
	public:
		using WalkCallback = DelegateRef<WalkResult(PathView path, const FileStat& stat)>;

	public:
		virtual Ref<File> open(PathView path, AccessFlags flags = AccessFlags::Read)                                          = 0;
		virtual Ref<Blob> map(PathView path, AccessFlags flags = AccessFlags::Read, usize offset = 0, usize size = ~usize(0)) = 0;
		virtual bool stat(PathView path, FileStat& out) const                                                                 = 0;

		virtual bool create_directory(PathView path, bool recursive = true) = 0;
		virtual bool remove(PathView path)                                  = 0;
		virtual bool copy(PathView src, PathView dst)                       = 0;
		virtual bool move(PathView src, PathView dst)                       = 0;

		virtual bool walk(PathView path, const WalkCallback& callback, WalkFlags flags = WalkFlags::Default) const = 0;
		inline bool walk(PathView path, WalkFlags flags, const WalkCallback& callback) { return walk(path, callback, flags); }

		[[nodiscard]] bool exists(PathView path) const
		{
			FileStat info;
			return stat(path, info);
		}

		[[nodiscard]] bool is_file(PathView path) const
		{
			FileStat info;
			return stat(path, info) && info.type == FileType::Regular;
		}

		[[nodiscard]] bool is_directory(PathView path) const
		{
			FileStat info;
			return stat(path, info) && info.type == FileType::Directory;
		}

		[[nodiscard]] Ref<Blob> read_all(PathView path) { return map(path, AccessFlags::Read); }

		bool write(PathView path, const void* data, usize size, AccessFlags flags = AccessFlags::Undefined)
		{
			if (data == nullptr && size != 0)
				return false;

			auto file = open(path, flags | AccessFlags::Write);

			if (file == nullptr)
				return false;

			const u8* bytes = static_cast<const u8*>(data);
			usize written   = 0;

			while (written < size)
			{
				const usize count = file->write(bytes + written, size - written);
				if (count == 0)
					return false;
				written += count;
			}

			return file->flush();
		}

		virtual WatchHandle watch(PathView path, WatchEventType types = WatchEventType::Any, bool recursive = false)
		{
			return {};
		}

		virtual void unwatch(WatchHandle id) {}

		friend class RootFS;
	};
} // namespace Trinex::VFS
