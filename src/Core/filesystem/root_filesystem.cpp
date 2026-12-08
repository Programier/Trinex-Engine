module Trinex.Core.FileSystem;

namespace Trinex
{
	trinex_api VFS::RootFS* rootfs()
	{
		static VFS::RootFS fs;
		return &fs;
	}

} // namespace Trinex

namespace Trinex::VFS
{
	namespace
	{
		class Redirector : public FileSystem
		{
		public:
			Path m_path;

		public:
			Redirector(const PathView& path) : m_path(path) {}

			Ref<File> open(PathView path, AccessFlags flags) override { return rootfs()->open(m_path / path, flags); }

			Ref<Blob> map(PathView path, AccessFlags flags, usize offset, usize size) override
			{
				return rootfs()->map(m_path / path, flags, offset, size);
			}

			bool stat(PathView path, FileStat& out) const override { return rootfs()->stat(m_path / path, out); }

			// clang-format off
			bool create_directory(PathView path, bool recursive) override { return rootfs()->create_directory(m_path / path, recursive); }
			bool remove(PathView path) override { return rootfs()->remove(m_path / path); }
			bool copy(PathView src, PathView dst) override { return rootfs()->copy(m_path / src, m_path / dst); }
			bool move(PathView src, PathView dst) override { return rootfs()->move(m_path / src, m_path / dst); }
			// clang-format on

			bool walk(PathView path, const WalkCallback& callback, WalkFlags flags = WalkFlags::Default) const override
			{
				return rootfs()->walk(
				        m_path / path,
				        [&callback, redirect_path = m_path](PathView resolved_path, const FileStat& stat) {
					        return callback(resolved_path.remove_prefix(redirect_path), stat);
				        },
				        flags);
			}

			WatchID watch(PathView path, WatchEventType types, bool recursive) override
			{
				return rootfs()->watch(m_path / path, types, recursive);
			}

			void unwatch(WatchID id) override { rootfs()->unwatch(id); }
		};
	} // namespace

	Ref<File> RootFS::open(PathView path, AccessFlags flags)
	{
		if (FileSystem* fs = resolve(path))
		{
			return fs->open(path, flags);
		}

		return nullptr;
	}

	Ref<Blob> RootFS::map(PathView path, AccessFlags flags, usize offset, usize size)
	{
		if (FileSystem* fs = resolve(path))
		{
			return fs->map(path, flags, offset, size);
		}

		return nullptr;
	}

	bool RootFS::stat(PathView path, FileStat& out) const
	{
		if (FileSystem* fs = resolve(path))
		{
			return fs->stat(path, out);
		}

		return false;
	}

	bool RootFS::create_directory(PathView path, bool recursive)
	{
		if (FileSystem* fs = resolve(path))
		{
			return fs->create_directory(path, recursive);
		}

		return false;
	}

	bool RootFS::remove(PathView path)
	{
		if (FileSystem* fs = resolve(path))
		{
			return fs->remove(path);
		}

		return false;
	}

	bool RootFS::copy(PathView src, PathView dst)
	{
		FileSystem* src_fs = resolve(src);
		FileSystem* dst_fs = resolve(dst);

		if (src_fs == nullptr || dst_fs == nullptr)
			return false;

		if (src_fs == dst_fs)
			return src_fs->copy(src, dst);

		if (!dst.parent().empty() && !dst_fs->create_directory(dst.parent()))
			return false;

		auto input  = src_fs->open(src, AccessFlags::Read);
		auto output = dst_fs->open(dst, AccessFlags::Write);

		if (input == nullptr || output == nullptr)
			return false;

		u8 buffer[64 * 1024];

		for (;;)
		{
			const usize read = input->read(buffer, sizeof(buffer));
			if (read == 0)
				break;

			usize written = 0;
			while (written < read)
			{
				const usize count = output->write(buffer + written, read - written);
				if (count == 0)
					return false;
				written += count;
			}
		}

		return output->flush();
	}

	bool RootFS::move(PathView src, PathView dst)
	{
		PathView source            = src;
		PathView destination       = dst;
		FileSystem* source_fs      = resolve(source);
		FileSystem* destination_fs = resolve(destination);

		if (source_fs == nullptr || destination_fs == nullptr)
			return false;

		if (source_fs == destination_fs)
			return source_fs->move(source, destination);

		return copy(src, dst) && source_fs->remove(source);
	}

	bool RootFS::walk(PathView path, const WalkCallback& callback, WalkFlags flags) const
	{
		Path mount_point;
		if (FileSystem* fs = resolve(path, &mount_point))
		{
			return fs->walk(
			        path,
			        [&callback, &mount_point](PathView relative_path, const FileStat& stat) {
				        return callback(mount_point / relative_path, stat);
			        },
			        flags);
		}

		return false;
	}

	WatchID RootFS::watch(PathView path, WatchEventType types, bool recursive)
	{
		Path mount_point;

		FileSystem* system = resolve(path, &mount_point);

		if (system == nullptr)
			return {};

		const WatchID id = system->watch(path, types, recursive);

		if (!id.is_valid())
			return {};

		m_watches.insert({id, Ref<FileSystem>::retain(system)});
		return id;
	}

	void RootFS::unwatch(WatchID id)
	{
		auto it = m_watches.find(id);

		if (it == m_watches.end())
			return;

		it->second->unwatch(id);
		m_watches.erase(it);
	}

	bool RootFS::mount(PathView point, PathView path)
	{
		const Path mount_point(point);
		const Path target(path);
		if (!mount_point.is_absolute() || !target.is_absolute() || mount_point.empty() || target.starts_with(mount_point))
			return false;

		return mount(mount_point, Ref<Redirector>::make(target));
	}

	bool RootFS::mount(PathView point, Ref<FileSystem> system)
	{
		const Path normalized_point(point);
		if (system == nullptr || normalized_point.empty() || !normalized_point.is_absolute())
			return false;

		if (m_file_systems.contains(normalized_point.path()))
			return false;

		m_file_systems.insert({String(normalized_point.path()), etl::move(system)});
		return true;
	}

	bool RootFS::unmount(PathView point)
	{
		const Path normalized_point(point);
		auto it = m_file_systems.find(normalized_point.path());

		if (it == m_file_systems.end())
			return false;

		Array<WatchID> watches;

		for (const auto& [id, system] : m_watches.container())
		{
			if (system.value() == it->second.value())
			{
				watches.push_back(id);
			}
		}

		for (WatchID id : watches)
		{
			unwatch(id);
		}

		m_file_systems.erase(it);
		return true;
	}

	FileSystem* RootFS::resolve(PathView& path, Path* mount_point) const
	{
		auto& container              = m_file_systems.container();
		const PathView original_path = path;
		FileSystem* result           = nullptr;
		Path result_point;

		for (auto& [mount, fs] : container)
		{
			const Path point(mount);
			if (original_path.starts_with(point.view()) && (result == nullptr || point.size() > result_point.size()))
			{
				result       = fs.value();
				result_point = point;
			}
		}

		if (result == nullptr)
			return nullptr;

		path = original_path.remove_prefix(result_point.view());
		if (mount_point)
			*mount_point = result_point;
		return result;
	}
} // namespace Trinex::VFS
