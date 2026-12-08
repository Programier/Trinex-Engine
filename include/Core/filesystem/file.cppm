export module Trinex.Core.FileSystem:File;
export import Trinex.Core.Blob;
export import Trinex.Core.Stream;
export import :Types;

namespace Trinex::VFS
{
	class FileSystem;

	class trinex_api File : public Stream
	{
	public:
		virtual FileSystem* filesystem() const                          = 0;
		virtual FileStat stat() const                                   = 0;
		virtual Ref<Blob> map(usize offset = 0, usize size = ~usize(0)) = 0;
	};
} // namespace Trinex::VFS
