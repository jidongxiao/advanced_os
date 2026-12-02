// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/fs_context.h>

static int myntfs_fill_super(struct super_block *sb, struct fs_context *fc)
{
	struct inode *root = new_inode(sb);

	if (!root)
		return -ENOMEM;

	root->i_ino = 5;
	root->i_mode = S_IFDIR | 0555;
	simple_inode_init_ts(root);
	root->i_op = &simple_dir_inode_operations;
	root->i_fop = &simple_dir_operations;

	sb->s_root = d_make_root(root);
	return sb->s_root ? 0 : -ENOMEM;
}

static int myntfs_get_tree(struct fs_context *fc)
{
	return get_tree_bdev(fc, myntfs_fill_super);
}

static const struct fs_context_operations myntfs_ctx_ops = {
	.get_tree = myntfs_get_tree,
};

static int myntfs_init_fs_context(struct fs_context *fc)
{
	fc->ops = &myntfs_ctx_ops;
	return 0;
}

static struct file_system_type myntfs_type = {
	.owner = THIS_MODULE,
	.name = "myntfs",
	.init_fs_context = myntfs_init_fs_context,
	.kill_sb = kill_block_super,
	.fs_flags = FS_REQUIRES_DEV,
};

static int __init myntfs_init(void)
{
	return register_filesystem(&myntfs_type);
}

static void __exit myntfs_exit(void)
{
	unregister_filesystem(&myntfs_type);
}

module_init(myntfs_init);
module_exit(myntfs_exit);
MODULE_LICENSE("GPL");
