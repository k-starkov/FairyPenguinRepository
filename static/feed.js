/************************************************************
    ABSTRACT: feed.js

    DESCRIPTION:

        This JavaScript file handles the news feed on homePage.html,
        including creating posts, liking, and commenting.

*************************************************************
    RESPONSIBILITIES:
        getLoggedInUser()           - Gets the current user's ID and name from localStorage.

        timeAgo()                   - Helper function to turn UTC timestamps into relative time
                                      (ex: "5m ago", "2h ago").

        createCommentElement()      - Builds a single comment card with like/unlike and
                                      delete buttons depending on user permissions.

        createPostElement()         - Creates a post card with the author's avatar, media,
                                      like button, and an expandable comments section.

        loadMorePosts()             - Fetches and renders friends posts in batches of 20
                                      as the user scrolls down the feed.

        ("createPostButton")        - Sends the new post's text and media to /posts/create
                                      and adds the post to the top of the feed.

        deletePost(postID)          - Calls /posts/delete/<uint> to delete a user's own post.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
14NOV2026:  Created initial feed.js to assist with making the post feed for the homepage.
            Updated feed.js to match our homePage.html and styles.css class/variable names.

15NOV2026:  Fixed a bug where the user initials were defaulting to "U".
            Added a helper function to transform post times into elapsed time since creation.
            Updated the innerHTML 'postCard' to look more appealing.
            Added a elipsis menu wrapper at the top right of a user owned post,
            giving them options to delete said post. (can contain edit option in the future)
            Added scrolling pagination.
            Refactored to comply with massive recent merges, and tailwindcss

17NOV2026:  Added a feature to use a users profile picture as their avatar.

PROGRAMMER: Mary Kemner
19NOV2026:  Fixed slight stylization to post containers.

PROGRAMMER: Kristofer Starkov
28NOV2026:  Added likes and comments to posts and comments (create, delete, like/unlike).

PROGRAMMER: Mary Kemner
29NOV2026:  Updated create post functionality to include and display images/videos that
            were uploaded with a file picker.

PROGRAMMER: Kristofer Starkov
02DEC2026:  Added the ability to upload and display multiple images/videos for a single post.
            Must select them from the file picker together.
            
*************************************************************/

function getLoggedInUser() {
    const storedUser = JSON.parse(localStorage.getItem("user") || "{}");
    return {
        userID: Number(localStorage.getItem("loggedInUserId") || storedUser.userID || localStorage.getItem("userID")),
        given_name: storedUser.given_name || "",
        surname: storedUser.surname || "",
        profile_picture: storedUser.profile_picture || ""
    };
}

function timeAgo(timestamp) {
    if (!timestamp) return "Just now";

    const postDate = new Date(timestamp.replace(" ", "T") + "Z");
    const seconds = Math.floor((Date.now() - postDate.getTime()) / 1000);

    if (isNaN(seconds) || seconds < 60) return "Just now";

    const minutes = Math.floor(seconds / 60);
    if (minutes < 60) return `${minutes}m ago`;

    const hours = Math.floor(minutes / 60);
    if (hours < 24) return `${hours}h ago`;

    const days = Math.floor(hours / 24);
    if (days < 7) return `${days}d ago`;

    return postDate.toLocaleDateString(undefined, { month: "short", day: "numeric" });
}

let offset = 0;
const limit = 20;
let isLoading = false;
let hasMorePosts = true;

const postsContainer = document.getElementById("postsContainer");
const feedLoadingMessage = document.getElementById("feedLoadingMessage");
const newPostContent = document.getElementById("newPostContent");
const createPostButton = document.getElementById("createPostButton");
const addImageIcon = document.getElementById("addImageIcon");
const postImageInput = document.getElementById("postImageInput");
const imageFileName = document.getElementById("imageFileName");

if (addImageIcon && postImageInput) {
    addImageIcon.addEventListener("click", () => {
        postImageInput.click();
    });

    postImageInput.addEventListener("change", () => {
        const files = Array.from(postImageInput.files);
        if (files.length === 0) {
            if (imageFileName) imageFileName.innerHTML = "";
            return;
        }

        let resultString = "";
        files.forEach((file, i) => {
            resultString = `${resultString}${i > 0 ? ", " : ""}${file.name}`;
            if (imageFileName) imageFileName.innerHTML = resultString;
        });
    });
}

// Single Comment Card (Like + Delete only)
function createCommentElement(comment, postOwnerID, onCommentDeleted) {
    const currentUser = getLoggedInUser();
    const commentDiv = document.createElement("div");
    commentDiv.className = "commentItem rounded-2xl border border-[#E5E7EB] dark:border-[#374151] forest:border-[#E6E2D6] dark:forest:border-[#2A4A3F] bg-linear-to-r from-[#F1F5F9] to-[#D5F6F0] dark:from-[#111827] dark:to-[#10303A] forest:from-[#F1EFE8] forest:to-[#D7F5E4] dark:forest:from-[#101C19] dark:forest:to-[#17342B] text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4] p-3.5 sm:p-4 flex flex-col gap-2 w-full min-w-0 shadow-2xs";
    commentDiv.id = `comment-${comment.commentID}`;

    const authorName = `${comment.given_name || "User"} ${comment.surname || ""}`.trim();
    const isCommentAuthor = Number(comment.userID) === currentUser.userID;
    const isPostOwner = Number(postOwnerID) === currentUser.userID;

    const getCommentLikeBtnClass = (isLiked) =>
        `commentLikeBtn rounded-full px-2.5 py-0.5 sm:px-3.5 sm:py-1 text-xs font-semibold cursor-pointer transition border ${
            isLiked
                ? "border-transparent bg-linear-to-br from-[#52e4c9] to-[#03ada4] text-white dark:from-[#5EEAD4] dark:to-[#14B8A6] dark:text-[#111827] forest:from-[#34D399] forest:to-[#059669] dark:forest:from-[#6EE7B7] dark:forest:to-[#10B981] dark:forest:text-[#101C19] shadow-2xs"
                : "border-[#0D9488]/40 dark:border-[#5EEAD4]/40 forest:border-[#059669]/40 dark:forest:border-[#6EE7B7]/40 bg-[#5EEAD4]/20 dark:bg-[#0D9488]/25 forest:bg-[#6EE7B7]/25 dark:forest:bg-[#059669]/25 text-[#0D9488] dark:text-[#5EEAD4] forest:text-[#059669] dark:forest:text-[#6EE7B7] hover:brightness-105"
        }`;

    commentDiv.innerHTML = `
        <div class="flex flex-row items-center justify-between gap-2">
            <div class="min-w-0">
                <span class="font-bold text-sm sm:text-base text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4]"></span>
                <span class="commentTime text-xs text-[#6B7280] dark:text-[#9CA3AF] ml-2"></span>
            </div>
            <div class="commentActions flex flex-row items-center gap-2 text-xs shrink-0"></div>
        </div>
        <p class="commentBody text-left text-sm sm:text-base w-full min-w-0 text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4] whitespace-pre-wrap" style="overflow-wrap: anywhere; word-break: break-word;"></p>
        <div class="flex flex-row items-center gap-2 text-xs sm:text-sm mt-0.5">
            <button type="button" class="${getCommentLikeBtnClass(comment.is_liked)}">
                ${comment.is_liked ? "Liked" : "Like"}
            </button>
            <span class="commentLikeCount font-medium text-[#6B7280] dark:text-[#9CA3AF]">${comment.like_count || 0}</span>
        </div>
    `;

    commentDiv.querySelector("span.font-bold").textContent = authorName;
    commentDiv.querySelector(".commentTime").textContent = timeAgo(comment.created_at);
    commentDiv.querySelector(".commentBody").textContent = comment.content || "";

    let commentIsLiked = Boolean(comment.is_liked);
    const likeBtn = commentDiv.querySelector(".commentLikeBtn");
    const likeCountEl = commentDiv.querySelector(".commentLikeCount");

    likeBtn.addEventListener("click", async () => {
        const endpoint = commentIsLiked
            ? `/comments/unlike/${comment.commentID}`
            : `/comments/like/${comment.commentID}`;
        likeBtn.disabled = true;

        try {
            const response = await fetch(endpoint, {
                method: "POST",
                credentials: "same-origin"
            });
            if (!response.ok) throw new Error(await response.text());

            const data = await response.json();
            commentIsLiked = Boolean(data.is_liked);

            likeBtn.textContent = commentIsLiked ? "Liked" : "Like";
            likeBtn.className = getCommentLikeBtnClass(commentIsLiked);
            likeCountEl.textContent = data.like_count;
        } catch (error) {
            console.error("Failed to toggle comment like:", error);
        } finally {
            likeBtn.disabled = false;
        }
    });

    const actionsEl = commentDiv.querySelector(".commentActions");

    if (isCommentAuthor || isPostOwner) {
        const deleteBtn = document.createElement("button");
        deleteBtn.type = "button";
        deleteBtn.className = "font-semibold text-[#6B7280] dark:text-[#9CA3AF] hover:text-red-600 dark:hover:text-red-400 cursor-pointer";
        deleteBtn.textContent = "Delete";

        deleteBtn.addEventListener("click", async () => {
            try {
                const response = await fetch(`/comments/delete/${comment.commentID}`, {
                    method: "DELETE",
                    credentials: "same-origin"
                });
                if (!response.ok) throw new Error(await response.text());

                commentDiv.remove();
                if (onCommentDeleted) onCommentDeleted();
            } catch (error) {
                console.error("Failed to delete comment:", error);
            }
        });

        actionsEl.appendChild(deleteBtn);
    }

    return commentDiv;
}

// Single Post Card
function createPostElement(post) {
    const currentUser = getLoggedInUser();
    const article = document.createElement("article");
    article.className = "newsPost rounded-2xl border border-[#E5E7EB] dark:border-[#374151] forest:border-[#E6E2D6] dark:forest:border-[#2A4A3F] bg-linear-160 from-white via-[#E3F8F4] to-[#C6F4EC] dark:from-[#1F2937] dark:via-[#10303A] dark:to-[#0D5F63] forest:via-[#E8F8EF] forest:to-[#C4F1DC] dark:forest:from-[#1C3029] dark:forest:via-[#17342B] dark:forest:to-[#0F5A45] text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4] shadow-[0_0_15px_rgba(0,0,0,0.1)] p-5 lg:p-8 mt-4 w-full h-auto text-left";
    article.id = `post-${post.postID}`;

    const fullName = `${post.given_name || "User"} ${post.surname || ""}`.trim();
    const firstInitial = (post.given_name || "U").charAt(0);
    const lastInitial = (post.surname || "").charAt(0);
    const initials = `${firstInitial}${lastInitial}`.toUpperCase();

    const getPostLikeBtnClass = (isLiked) =>
        `likeButton h-9 sm:h-11 flex flex-row gap-1.5 items-center justify-center rounded-full px-3 sm:px-5 text-xs sm:text-sm font-semibold cursor-pointer transition shrink-0 border ${
            isLiked
                ? "border-transparent bg-linear-to-br from-[#52e4c9] to-[#03ada4] text-white dark:from-[#5EEAD4] dark:to-[#14B8A6] dark:text-[#111827] forest:from-[#34D399] forest:to-[#059669] dark:forest:from-[#6EE7B7] dark:forest:to-[#10B981] dark:forest:text-[#101C19] shadow-sm"
                : "border-[#0D9488]/40 dark:border-[#5EEAD4]/40 forest:border-[#059669]/40 dark:forest:border-[#6EE7B7]/40 bg-[#5EEAD4]/20 dark:bg-[#0D9488]/25 forest:bg-[#6EE7B7]/25 dark:forest:bg-[#059669]/25 text-[#0D9488] dark:text-[#5EEAD4] forest:text-[#059669] dark:forest:text-[#6EE7B7] hover:brightness-105"
        }`;

    article.innerHTML = `
        <header class="postHeader flex flex-row items-center justify-between mb-3.5">
            <div class="flex flex-row items-center gap-3.5">
                <div class="postAvatar w-[3.25em] h-[3.25em] rounded-full bg-linear-to-br from-[#52e4c9] to-[#03ada4] text-white dark:from-[#5EEAD4] dark:to-[#14B8A6] dark:text-[#111827] forest:from-[#34D399] forest:to-[#059669] dark:forest:from-[#6EE7B7] dark:forest:to-[#10B981] dark:forest:text-[#101C19] flex items-center justify-center text-lg font-bold overflow-hidden shrink-0"></div>
                <div>
                    <h4 class="postAuthorName text-lg lg:text-xl font-bold text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4]"></h4>
                    <span class="postTimestamp text-xs sm:text-sm text-[#6B7280] dark:text-[#9CA3AF]"></span>
                </div>
            </div>
        </header>

        <div class="postContent my-3 w-full min-w-0">
            <p class="postBody text-left text-base lg:text-lg leading-relaxed w-full min-w-0 text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4] whitespace-pre-wrap" style="overflow-wrap: anywhere; word-break: break-word;"></p>
        </div>

        <div class="postStats flex flex-row items-center justify-start gap-2.5 text-sm sm:text-base text-[#6B7280] dark:text-[#9CA3AF] mt-4 pb-2.5 border-b border-[#0D9488]/20 dark:border-[#374151] forest:border-[#059669]/20 dark:forest:border-[#2A4A3F]">
            <span class="postLikeCount font-medium">${post.like_count || 0} ${(post.like_count || 0) === 1 ? "Like" : "Likes"}</span>
            <span>&bull;</span>
            <button type="button" class="toggleCommentsBtn font-medium cursor-pointer underline hover:text-[#0D9488] dark:hover:text-[#5EEAD4] forest:hover:text-[#059669] dark:forest:hover:text-[#6EE7B7]">
                ${post.comment_count || 0} ${(post.comment_count || 0) === 1 ? "Comment" : "Comments"}
            </button>
        </div>

        <footer class="postInteractions w-full flex flex-nowrap flex-row items-center gap-2 sm:gap-2.5 mt-3.5">
            <button type="button" class="${getPostLikeBtnClass(post.is_liked)}">
                <svg xmlns="http://www.w3.org/2000/svg" class="icon size-[1.1em] sm:size-[1.2em]" viewBox="0 0 1024 1024"><path d="M608 256a53.333333 53.333333 0 0 0-106.666667 0v42.666667a202.666667 202.666667 0 0 1-170.666666 200.106666V725.333333A96 96 0 0 0 426.666667 821.333333h298.666666l2.730667 0.128c7.381333 0.64 16.810667-2.048 26.794667-12.032 10.282667-10.282667 19.541333-27.008 24.661333-48.725333l41.685333-208.64A53.248 53.248 0 0 0 768 501.333333h-128a32 32 0 0 1-32-32V256zM160 810.666667a10.666667 10.666667 0 0 0 10.666667 10.666666h85.333333a10.666667 10.666667 0 0 0 10.666667-10.666666v-309.333334H170.666667a10.666667 10.666667 0 0 0-10.666667 10.666667v298.666667z m512-373.333334H768A117.333333 117.333333 0 0 1 885.333333 554.666667c0 2.133333-0.213333 4.224-0.64 6.314666l-42.666666 213.333334-0.213334 0.981333c-7.168 30.592-21.205333 58.88-41.685333 79.36-20.224 20.224-46.506667 32.341333-75.093333 30.677333H426.666667c-38.698667 0-75.946667-14.08-104.96-39.253333a74.581333 74.581333 0 0 1-65.706667 39.253333H170.666667A74.666667 74.666667 0 0 1 96 810.666667v-298.666667A74.666667 74.666667 0 0 1 170.666667 437.333333h128A138.666667 138.666667 0 0 0 437.333333 298.666667V256a117.333333 117.333333 0 0 1 234.666667 0v181.333333z" fill="currentColor" /></svg>
                <span class="likeBtnLabel">${post.is_liked ? "Liked" : "Like"}</span>
            </button>
            <button type="button" class="commentButton h-9 sm:h-11 flex flex-row gap-1.5 items-center justify-center rounded-full px-3 sm:px-5 text-xs sm:text-sm font-semibold bg-linear-to-br from-[#52e4c9] to-[#03ada4] text-white dark:from-[#5EEAD4] dark:to-[#14B8A6] dark:text-[#111827] forest:from-[#34D399] forest:to-[#059669] dark:forest:from-[#6EE7B7] dark:forest:to-[#10B981] dark:forest:text-[#101C19] shadow-sm cursor-pointer hover:brightness-105 transition shrink-0">
                <svg class="size-[0.95em] sm:size-[1.05em]" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><use href="#i-chat"/></svg>
                Comment
            </button>
            <input type="text" placeholder="Write a comment..." class="commentInput h-9 sm:h-11 rounded-full border border-[#E5E7EB] dark:border-[#374151] forest:border-[#E6E2D6] dark:forest:border-[#2A4A3F] bg-linear-to-r from-[#F1F5F9] to-[#D5F6F0] dark:from-[#111827] dark:to-[#10303A] forest:from-[#F1EFE8] forest:to-[#D7F5E4] dark:forest:from-[#101C19] dark:forest:to-[#17342B] text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4] placeholder:text-[#6B7280] dark:placeholder:text-[#9CA3AF] px-3.5 sm:px-4 text-xs sm:text-sm flex-1 w-full min-w-0 outline-none focus:border-[#0D9488] dark:focus:border-[#5EEAD4] forest:focus:border-[#059669] dark:forest:focus:border-[#6EE7B7]">
        </footer>

        <section class="commentsSection hidden mt-3.5 pt-2 flex flex-col gap-2.5 w-full min-w-0">
            <div class="commentsList flex flex-col gap-2.5 w-full min-w-0"></div>
        </section>
    `;

    const avatarEl = article.querySelector(".postAvatar");
    avatarEl.style.width = "3.25em";
    avatarEl.style.height = "3.25em";
    avatarEl.style.overflow = "hidden";
    avatarEl.style.flexShrink = "0";

    if (post.profile_picture) {
        const img = document.createElement("img");
        img.src = post.profile_picture.replace("./profile_pictures/", "/profile/pictures/");
        img.alt = `${fullName}'s profile picture`;
        img.style.width = "100%";
        img.style.height = "100%";
        img.style.objectFit = "cover";
        img.style.display = "block";
        avatarEl.appendChild(img);
    } else {
        avatarEl.textContent = initials;
    }

    article.querySelector(".postAuthorName").textContent = fullName;
    article.querySelector(".postTimestamp").textContent = timeAgo(post.created_at);
    article.querySelector(".postBody").textContent = post.content || "";

    const postContentEl = article.querySelector(".postContent");
    const mediaList = Array.isArray(post.media)
        ? post.media
        : (post.media_url || post.image_url || post.media ? [post.media_url || post.image_url || post.media] : []);

    mediaList.forEach(mediaItem => {
        const rawSrc = typeof mediaItem === "string"
            ? mediaItem
            : (mediaItem.mediaURL || mediaItem.media_url || mediaItem.url || mediaItem.file_path || mediaItem.path);
        const mediaType = typeof mediaItem === "object"
            ? (mediaItem.media_type || mediaItem.type || "").toLowerCase()
            : "";

        if (!rawSrc) {
            return;
        }

        const src = rawSrc.replace(/^\.\//, "/");
        const isVideo = mediaType.startsWith("video/") || /\.(mp4|webm|ogg|mov)$/i.test(src);

        if (isVideo) {
            const videoWrapper = document.createElement("div");
            videoWrapper.className = "mt-3.5 inline-block max-w-full rounded-xl overflow-hidden bg-black align-top";
            videoWrapper.style.overflowAnchor = "none";

            const postVideo = document.createElement("video");
            postVideo.src = src;
            postVideo.controls = true;
            postVideo.playsInline = true;
            postVideo.preload = "metadata";
            postVideo.className = "block max-h-[26rem] w-auto max-w-full";
            postVideo.style.transform = "translate3d(0, 0, 0)";

            videoWrapper.appendChild(postVideo);
            postContentEl.appendChild(videoWrapper);
        } else {
            const postImg = document.createElement("img");
            postImg.src = src;
            postImg.alt = "Post attachment";
            postImg.className = "mt-3.5 rounded-xl max-h-[26rem] w-auto max-w-full object-contain";
            postContentEl.appendChild(postImg);
        }
    });

    // Post Like / Unlike
    let postIsLiked = Boolean(post.is_liked);
    const likeBtn = article.querySelector(".likeButton");
    const likeBtnLabel = article.querySelector(".likeBtnLabel");
    const likeCountEl = article.querySelector(".postLikeCount");

    likeBtn.addEventListener("click", async () => {
        const endpoint = postIsLiked ? `/posts/unlike/${post.postID}` : `/posts/like/${post.postID}`;
        likeBtn.disabled = true;

        try {
            const response = await fetch(endpoint, {
                method: "POST",
                credentials: "same-origin"
            });
            if (!response.ok) throw new Error(await response.text());

            const data = await response.json();
            postIsLiked = Boolean(data.is_liked);

            if (likeBtnLabel) likeBtnLabel.textContent = postIsLiked ? "Liked" : "Like";
            likeBtn.className = getPostLikeBtnClass(postIsLiked);
            likeCountEl.textContent = `${data.like_count} ${data.like_count === 1 ? "Like" : "Likes"}`;
        } catch (error) {
            console.error("Failed to toggle post like:", error);
        } finally {
            likeBtn.disabled = false;
        }
    });

    // Comments Section
    let commentCount = Number(post.comment_count || 0);
    let commentsLoaded = false;

    const toggleCommentsBtn = article.querySelector(".toggleCommentsBtn");
    const commentsSection = article.querySelector(".commentsSection");
    const commentsList = article.querySelector(".commentsList");
    const commentInput = article.querySelector(".commentInput");
    const commentBtn = article.querySelector(".commentButton");

    function updateCommentCountDisplay(newCount) {
        commentCount = Math.max(0, newCount);
        toggleCommentsBtn.textContent = `${commentCount} ${commentCount === 1 ? "Comment" : "Comments"}`;
    }

    async function fetchAndRenderComments() {
        commentsList.innerHTML = `<p class="text-sm text-[#6B7280] dark:text-[#9CA3AF]">Loading comments...</p>`;
        try {
            const response = await fetch(`/comments/post/${post.postID}`, {
                credentials: "same-origin"
            });
            if (!response.ok) throw new Error(await response.text());

            const comments = await response.json();
            commentsList.innerHTML = "";
            commentsLoaded = true;

            if (comments.length === 0) {
                commentsList.innerHTML = `<p class="emptyCommentsMsg text-sm text-[#6B7280] dark:text-[#9CA3AF]">No comments yet.</p>`;
            } else {
                comments.forEach(c => {
                    commentsList.appendChild(
                        createCommentElement(c, post.userID, () => updateCommentCountDisplay(commentCount - 1))
                    );
                });
            }
        } catch (error) {
            console.error("Failed to load comments:", error);
            commentsList.innerHTML = `<p class="text-sm text-[#6B7280] dark:text-[#9CA3AF]">Could not load comments.</p>`;
        }
    }

    toggleCommentsBtn.addEventListener("click", async () => {
        const isHidden = commentsSection.classList.toggle("hidden");
        if (!isHidden && !commentsLoaded) {
            await fetchAndRenderComments();
        }
    });

    async function submitComment() {
        const content = commentInput.value.trim();
        if (!content) return;

        commentBtn.disabled = true;
        try {
            const response = await fetch("/comments/create", {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                credentials: "same-origin",
                body: JSON.stringify({
                    postID: Number(post.postID),
                    content: content
                })
            });

            if (!response.ok) throw new Error(await response.text());

            const createdComment = await response.json();
            commentInput.value = "";
            commentsSection.classList.remove("hidden");

            if (!commentsLoaded) {
                await fetchAndRenderComments();
            } else {
                const emptyMsg = commentsList.querySelector(".emptyCommentsMsg");
                if (emptyMsg) emptyMsg.remove();

                commentsList.appendChild(
                    createCommentElement(createdComment, post.userID, () => updateCommentCountDisplay(commentCount - 1))
                );
            }

            updateCommentCountDisplay(commentCount + 1);
        } catch (error) {
            console.error("Failed to create comment:", error);
        } finally {
            commentBtn.disabled = false;
        }
    }

    commentBtn.addEventListener("click", submitComment);
    commentInput.addEventListener("keydown", (e) => {
        if (e.key === "Enter") submitComment();
    });

    // Post Owner Menu (Delete Post)
    if (Number(post.userID) === currentUser.userID) {
        const menuWrapper = document.createElement("div");
        menuWrapper.className = "postMenuWrapper relative";

        menuWrapper.innerHTML = `
            <button type="button" class="postMenuBtn px-2 text-lg font-bold cursor-pointer text-[#111827] dark:text-[#F9FAFB] forest:text-[#172033] dark:forest:text-[#F0FDF4]" aria-label="Post options">&#8942;</button>
            <div class="postMenuDropdown hidden absolute right-0 mt-2 min-w-[125px] rounded-xl border border-[#E5E7EB] bg-white p-1 shadow-lg dark:border-[#374151] dark:bg-[#1F2937] forest:border-[#E6E2D6] dark:forest:border-[#2A4A3F] dark:forest:bg-[#1C3029] z-10">
                <button type="button" class="deletePostButton w-full rounded-lg px-3 py-1.5 text-left text-sm font-semibold text-red-600 hover:bg-red-500/10 dark:text-red-400 cursor-pointer">Delete</button>
            </div>
        `;

        const menuBtn = menuWrapper.querySelector(".postMenuBtn");
        const dropdown = menuWrapper.querySelector(".postMenuDropdown");
        const deleteBtn = menuWrapper.querySelector(".deletePostButton");

        menuBtn.addEventListener("click", (e) => {
            e.stopPropagation();
            document.querySelectorAll(".postMenuDropdown").forEach(el => {
                if (el !== dropdown) el.classList.add("hidden");
            });
            dropdown.classList.toggle("hidden");
        });

        deleteBtn.addEventListener("click", () => deletePost(post.postID));

        article.querySelector(".postHeader").appendChild(menuWrapper);
    }

    return article;
}

// GET feed posts (GET /posts/feed/<uint>)
async function loadMorePosts() {
    if (isLoading || !hasMorePosts || !postsContainer) {
        return;
    }

    const currentUser = getLoggedInUser();
    if (!currentUser.userID) return;

    isLoading = true;
    if (feedLoadingMessage) {
        feedLoadingMessage.classList.remove("hidden");
    }

    try {
        const response = await fetch(`/posts/feed/${currentUser.userID}?limit=${limit}&offset=${offset}`, {
            credentials: "same-origin"
        });
        if (!response.ok) {
            throw new Error(await response.text());
        }

        const posts = await response.json();

        posts.forEach(post => {
            postsContainer.appendChild(createPostElement(post));
        });

        offset += posts.length;

        if (posts.length < limit) {
            hasMorePosts = false;
        }
    } catch (error) {
        console.error("Failed to load feed:", error);
    } finally {
        isLoading = false;
        if (feedLoadingMessage) {
            feedLoadingMessage.classList.add("hidden");
        }
    }
}

// Create a new post (POST /posts/create)
if (createPostButton && newPostContent) {
    createPostButton.addEventListener("click", async () => {
        const content = newPostContent.value.trim();
        const hasFiles = postImageInput && postImageInput.files && postImageInput.files.length > 0;

        if (!content && !hasFiles) {
            return;
        }

        const currentUser = getLoggedInUser();
        const formData = new FormData();
        if (content) {
            formData.append("content", content);
        }
        if (hasFiles) {
            for (let i = 0; i < postImageInput.files.length; i++) {
                formData.append("media", postImageInput.files[i]);
            }
        }

        createPostButton.disabled = true;

        try {
            const response = await fetch("/posts/create", {
                method: "POST",
                credentials: "same-origin",
                body: formData
            });

            if (!response.ok) {
                throw new Error(await response.text());
            }

            const createdPost = await response.json();
            if (!createdPost.given_name) {
                const nameHeader = document.getElementById("loggedInUserName");
                const fullName = currentUser.given_name
                    ? `${currentUser.given_name} ${currentUser.surname}`.trim()
                    : (nameHeader ? nameHeader.innerText.trim() : "");
                if (fullName && fullName !== "User Name") {
                    const parts = fullName.split(" ");
                    createdPost.given_name = parts[0];
                    createdPost.surname = parts.slice(1).join(" ");
                }
            }

            postsContainer.prepend(createPostElement(createdPost));
            offset += 1;
            newPostContent.value = "";
            if (postImageInput) postImageInput.value = "";
            if (imageFileName) imageFileName.textContent = "";
            const createPostModal = document.getElementById("createPostModal");
            if (createPostModal && typeof createPostModal.close === "function") {
                createPostModal.close();
            }
        } catch (error) {
            console.error("Failed to create post:", error);
        } finally {
            createPostButton.disabled = false;
        }
    });
}

// Delete a post (DELETE /posts/delete/<uint>)
async function deletePost(postID) {
    try {
        const response = await fetch(`/posts/delete/${postID}`, {
            method: "DELETE",
            credentials: "same-origin"
        });

        if (!response.ok) {
            throw new Error(await response.text());
        }

        const postElement = document.getElementById(`post-${postID}`);
        if (postElement) {
            postElement.remove();
            offset = Math.max(0, offset - 1);
        }
    } catch (error) {
        console.error("Failed to delete post:", error);
    }
}

loadMorePosts();

const homePageScrollContainer = document.querySelector(".homePage");
if (homePageScrollContainer) {
    homePageScrollContainer.addEventListener("scroll", () => {
        if (homePageScrollContainer.scrollTop + homePageScrollContainer.clientHeight >= homePageScrollContainer.scrollHeight - 200) {
            loadMorePosts();
        }
    });
}

window.addEventListener("scroll", () => {
    if (window.innerHeight + window.scrollY >= document.body.offsetHeight - 200) {
        loadMorePosts();
    }
});

document.addEventListener("click", () => {
    document.querySelectorAll(".postMenuDropdown").forEach(el => el.classList.add("hidden"));
});