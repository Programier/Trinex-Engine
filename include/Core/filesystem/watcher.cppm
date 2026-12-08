export module Trinex.Core.FileSystem:Watcher;
export import Trinex.Core.Types.Path;

namespace Trinex::VFS
{
	struct WatchEventType
	{
		enum Enum : u32
		{
			Undefined = 0,
			Created   = trinex_bit(0),
			Removed   = trinex_bit(1),
			Modified  = trinex_bit(2),
			Renamed   = trinex_bit(3),
			Metadata  = trinex_bit(4),
			Any       = Created | Removed | Modified | Renamed | Metadata,
		};

		trinex_bitfield_enum_struct(WatchEventType, u32);
	};

	struct WatchEvent
	{
		WatchEventType type = WatchEventType::Undefined;
		Path dst;
		Path src;
	};
} // namespace Trinex::VFS
