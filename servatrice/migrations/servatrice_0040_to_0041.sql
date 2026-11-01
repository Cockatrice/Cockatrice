-- Servatrice db migration from version 40 to version 41

-- Deck collection sync and version history.
-- guid identifies a deck across renames. hash detects content changes.
-- last_modified and deleted drive newest-wins and tombstones.
-- Every hash-changing upload stores a version, pruned to the retention limit.

ALTER TABLE `cockatrice_decklist_files`
  ADD COLUMN `guid` char(36) NULL AFTER `tags`,
  ADD COLUMN `hash` char(40) NULL AFTER `guid`,
  ADD COLUMN `last_modified` datetime NULL AFTER `hash`,
  ADD COLUMN `deleted` tinyint(1) NOT NULL DEFAULT 0 AFTER `last_modified`;

-- Rows created before this migration only get a last_modified when a client
-- re-uploads them, so every sync check would keep reporting them as changed.
-- Backfill from the upload time once, here, instead of carrying a
-- "last_modified is null" branch in the poll query forever.
UPDATE `cockatrice_decklist_files` SET `last_modified` = `upload_time` WHERE `last_modified` IS NULL;

CREATE TABLE IF NOT EXISTS `cockatrice_deck_versions` (
  `id` int(7) unsigned zerofill NOT NULL auto_increment,
  `deck_id` int(7) unsigned zerofill NOT NULL,
  `version_no` int(7) unsigned NOT NULL,
  `content` text NOT NULL,
  `hash` char(40) NULL,
  `created_at` datetime NOT NULL,
  `created_by_clientid` varchar(15) NULL,
  PRIMARY KEY  (`id`),
  KEY `deck_id` (`deck_id`),
  FOREIGN KEY(`deck_id`) REFERENCES `cockatrice_decklist_files`(`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 DEFAULT COLLATE utf8mb4_unicode_ci;

UPDATE cockatrice_schema_version SET version=41 WHERE version=40;
