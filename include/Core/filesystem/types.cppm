export module Trinex.Core.FileSystem:Types;
export import Trinex.Core.Types;
export import Trinex.Core.ETL;

export namespace Trinex::VFS
{
	struct AccessFlags
	{
		enum Enum : u8
		{
			Undefined = 0,
			Read      = trinex_bit(0),
			Write     = trinex_bit(1),
			ReadWrite = Read | Write,
			Append    = trinex_bit(2) | Write,
		};

		trinex_bitfield_enum_struct(AccessFlags, u8);
	};

	struct FileType
	{
		enum Enum : u8
		{
			Undefined,
			Regular,
			Directory,
			Other,
		};
		trinex_enum_struct(FileType);
	};

	struct WalkFlags
	{
		enum Enum : u8
		{
			Undefined   = 0,
			Files       = trinex_bit(0),
			Directories = trinex_bit(1),
			Recursive   = trinex_bit(2),
			Default     = Files | Directories,
		};

		trinex_bitfield_enum_struct(WalkFlags, u8);
	};

	struct WalkResult
	{
		enum Enum : u8
		{
			Continue = 0,
			Skip     = 1,
			Stop     = 2,
		};
		trinex_enum_struct(WalkResult);
	};

	struct FileStat
	{
		FileType type     = FileType::Undefined;
		u64 size          = 0;
		u64 accessed_time = 0;
		u64 modified_time = 0;
		u64 created_time  = 0;
	};

	using WatchHandle = LinearHandle<class Watcher>;
} // namespace Trinex::VFS
