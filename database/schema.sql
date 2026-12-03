/************************************************************
    ABSTRACT: schema.sql
 
    DESCRIPTION:

    This file is the intial MySQL database schema.
    This is to be used for your local environments.

    This schema contains 9 tables
    user_profile:	data about individual users
    posts:		    data about posts
    post_media:	    data about media for posts
    friendships:	data about user relations
    messages:	    data about user to user messages
    message_media:	data about media for messages
    post_likes:	    data to store post 'like' engagement
    comments:	    data about comments on posts
    comment_likes:	data to store comment 'like' engagement

*************************************************************

REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
18OCT2026:  Created initial schema.sql file

PROGRAMMER: Kristofer Starkov
21OCT2026:  Fixed typo, added a missing comma to friendships table.
            Reformatted Abstract and Description sections.

            Changed the name of the database from
            fairypenguindb to vibenest_db.

PROGRAMMER: Kristofer Starkov
18NOV2026:  Added a `requested_by` column to `friendships` table.
            This fixes a bug in the models/Friendship.cpp acceptFriendRequest() function.
            
 PROGRAMMER: Rishi Kathram
 22NOV2026:  Added the deleted_chats table to track
             chat deletion separately for each user.
             Stores the latest hidden message ID without
             permanently deleting messages or media.

*************************************************************/

CREATE DATABASE IF NOT EXISTS vibenest_db;
USE vibenest_db;


-- 1. Create user_profile Table
CREATE TABLE `vibenest_db`.`user_profile` (
  `userID` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `email_address` VARCHAR(255) NOT NULL,
  `password_hash` VARCHAR(255) NOT NULL,
  `given_name` VARCHAR(100) NULL DEFAULT NULL,
  `surname` VARCHAR(100) NULL DEFAULT NULL,
  `registered_at` DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `user_bio` TEXT NULL DEFAULT NULL,
  `profile_picture` VARCHAR(255) NULL DEFAULT NULL,
  `color_scheme` VARCHAR(50) NULL DEFAULT NULL,
  PRIMARY KEY (`userID`),
  UNIQUE INDEX `email_address_UNIQUE` (`email_address` ASC)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 2. Create posts Table
CREATE TABLE `vibenest_db`.`posts` (
  `postID` INT UNSIGNED NOT NULL AUTO_INCREMENT,
  `userID` INT UNSIGNED NOT NULL,
  `content` TEXT NULL DEFAULT NULL,
  `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`postID`),
  CONSTRAINT `fk_posts_user`
    FOREIGN KEY (`userID`)
    REFERENCES `vibenest_db`.`user_profile` (`userID`)
    ON DELETE CASCADE
    ON UPDATE NO ACTION
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 3. Create post_media Table
CREATE TABLE `vibenest_db`.`post_media` (
    `mediaID` INT UNSIGNED NOT NULL AUTO_INCREMENT,
    `postID` INT UNSIGNED NOT NULL,
    `media_type` ENUM('image/png', 'image/jpeg', 'video/mp4') NOT NULL, 
    `mediaURL` VARCHAR(255) NOT NULL,
    `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`mediaID`),
    CONSTRAINT `fk_post_media_post` FOREIGN KEY (`postID`) 
        REFERENCES `vibenest_db`.`posts` (`postID`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 4. Create friendships Table
CREATE TABLE `vibenest_db`.`friendships` (
    `userID_lower` INT UNSIGNED NOT NULL,
    `userID_higher` INT UNSIGNED NOT NULL,
    `status` ENUM('pending', 'accepted', 'blocked') NOT NULL DEFAULT 'pending',
    `requested_by` INT UNSIGNED NOT NULL,
    `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`userID_lower`, `userID_higher`),
    KEY `idx_higher_lower` (`userID_higher`, `userID_lower`),
    CONSTRAINT `fk_friendships_lower` FOREIGN KEY (`userID_lower`) 
        REFERENCES `vibenest_db`.`user_profile` (`userID`) ON DELETE CASCADE,
    CONSTRAINT `fk_friendships_higher` FOREIGN KEY (`userID_higher`) 
        REFERENCES `vibenest_db`.`user_profile` (`userID`) ON DELETE CASCADE,
    CONSTRAINT `fk_friendships_requested_by` FOREIGN KEY (`requested_by`) 
        REFERENCES `vibenest_db`.`user_profile` (`userID`) ON DELETE CASCADE,
    CONSTRAINT `chk_id_order` CHECK (`userID_lower` < `userID_higher`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 5. Create messages Table
CREATE TABLE `vibenest_db`.`messages` (
    `messageID` INT UNSIGNED NOT NULL AUTO_INCREMENT,
    `senderID` INT UNSIGNED NOT NULL,
    `receiverID` INT UNSIGNED NOT NULL,
    `content` TEXT DEFAULT NULL,
    `is_read` BOOLEAN NOT NULL DEFAULT FALSE,
    `is_deleted` BOOLEAN NOT NULL DEFAULT FALSE,
    `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`messageID`),
    CONSTRAINT `fk_messages_sender` FOREIGN KEY (`senderID`) 
        REFERENCES `vibenest_db`.`user_profile` (`userID`) ON DELETE CASCADE,
    CONSTRAINT `fk_messages_receiver` FOREIGN KEY (`receiverID`) 
        REFERENCES `vibenest_db`.`user_profile` (`userID`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 6. Create message_media Table
CREATE TABLE `vibenest_db`.`message_media` (
    `mediaID` INT UNSIGNED NOT NULL AUTO_INCREMENT,
    `messageID` INT UNSIGNED NOT NULL,
    `media_type` ENUM('image/png', 'image/jpeg', 'video/mp4') NOT NULL, 
    `mediaURL` VARCHAR(255) NOT NULL,
    `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`mediaID`),
    CONSTRAINT `fk_message_media_message` FOREIGN KEY (`messageID`) 
        REFERENCES `vibenest_db`.`messages` (`messageID`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 7. Create post_likes Table
CREATE TABLE `vibenest_db`.`post_likes` (
    `post_likeID` INT UNSIGNED NOT NULL AUTO_INCREMENT,
    `postID` INT UNSIGNED NOT NULL,
    `userID` INT UNSIGNED NOT NULL,
    `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`post_likeID`),
    UNIQUE INDEX `idx_unique_user_post_like` (`userID`, `postID`),
    CONSTRAINT `fk_post_likes_post` FOREIGN KEY (`postID`) 
        REFERENCES `vibenest_db`.`posts` (`postID`) ON DELETE CASCADE,
    CONSTRAINT `fk_post_likes_user` FOREIGN KEY (`userID`) 
        REFERENCES `vibenest_db`.`user_profile` (`userID`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 8. Create comments Table
CREATE TABLE `vibenest_db`.`comments` (
    `commentID` INT UNSIGNED NOT NULL AUTO_INCREMENT,
    `postID` INT UNSIGNED NOT NULL,
    `userID` INT UNSIGNED NOT NULL,
    `content` TEXT NOT NULL,
    `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`commentID`),
    CONSTRAINT `fk_comments_post` FOREIGN KEY (`postID`) 
        REFERENCES `vibenest_db`.`posts` (`postID`) ON DELETE CASCADE,
    CONSTRAINT `fk_comments_user` FOREIGN KEY (`userID`) 
        REFERENCES `vibenest_db`.`user_profile` (`userID`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;


-- 9. Create comment_likes Table
CREATE TABLE `vibenest_db`.`comment_likes` (
    `comment_likeID` INT UNSIGNED NOT NULL AUTO_INCREMENT,
    `userID` INT UNSIGNED NOT NULL,
    `commentID` INT UNSIGNED NOT NULL,
    `created_at` TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (`comment_likeID`),
    UNIQUE INDEX `idx_unique_user_comment_like` (`userID`, `commentID`),
    CONSTRAINT `fk_comment_likes_user` FOREIGN KEY (`userID`) 
        REFERENCES `vibenest_db`.`user_profile` (`userID`) ON DELETE CASCADE,
    CONSTRAINT `fk_comment_likes_comment` FOREIGN KEY (`commentID`) 
        REFERENCES `vibenest_db`.`comments` (`commentID`) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `vibenest_db`.`deleted_chats` (
    `userID` INT UNSIGNED NOT NULL,
    `friendID` INT UNSIGNED NOT NULL,
    `deleted_through_messageID` INT UNSIGNED NOT NULL DEFAULT 0,

    PRIMARY KEY (`userID`, `friendID`),

    FOREIGN KEY (`userID`)
        REFERENCES `vibenest_db`.`user_profile` (`userID`)
        ON DELETE CASCADE,

    FOREIGN KEY (`friendID`)
        REFERENCES `vibenest_db`.`user_profile` (`userID`)
        ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;