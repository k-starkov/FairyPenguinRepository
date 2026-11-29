/************************************************************
    ABSTRACT: homePage.js

    DESCRIPTION:

        This JavaScript file applies functionality to the news feed,
        which will be implemented on the homePage.html
        NOTE: Still needs to be implemented.

*************************************************************
    RESPONSIBILITIES:
        getCurrentUserID()      - A temporary helper function to retrieve the userID until
                                  we get the SessionManager cookies sorted.

        timeAgo()               - A helper function to transform 'created_at' time from UTC into elapsed time.
                                  "Time since creation" will show how much "time ago" the post was created.

        createPostElement()     - Creates a 'post card' html div where a single post will be displayed.
                                - The div has a section for an avatar circle with user initials and post info.
                                - If the post->userID is the same as the current (viewing) userID, display a delete button.

        loadMorePosts()         - GETS and dynamically renders posts of users friends.
                                  NOTE: limit = 20, offset = 0 (to show the first 20),
                                        offset will increment by 20 thereafter.
                                - Keep loading until there are no more.

        ("submit-post-btn")     - Used to create a new post, add it to the top of the feed,
                                  adjust the offset, so that it doesn't display duplicate post.

        deletePost(postID)      - calls the /post/delete/<uint> API endpoint to delete a post.

**************************************************************
REVISION HISTORY ABSTRACT

PROGRAMMER: Kristofer Starkov
14NOV2026:  Created initial feed.js to assist with making the post feed for the homepage.
            Updated feed.js to match our homePage.html and styles.css class/variable names.

PROGRAMMER: Kristofer Starkov
15NOV2026:  Fixed a bug where the user initials were defaulting to "U".
            Added a helper function to transform post times into elapsed time since creation.
            Updated the innerHTML 'postCard' to look more appealing.
            Added a elipsis menu wrapper at the top right of a user owned post,
            giving them options to delete said post. (can contain edit option in the future)
            Added scrolling pagination.
            Refactored to comply with massive recent merges, and tailwindcss

PROGRAMMER: Kristofer Starkov
17NOV2026:  Added a feature to use a users profile picture as their avatar.

PROGRAMMER: Mary Kemner
19NOV2026:  Fixed slight stylization to post containers.
            
PROGRAMMER: Kristofer Starkov
21NOV2026:  Updated to 

PROGRAMMER: Mary Kemner
29NOV2026:  Updated create post functionality to include and display images that 
            were uploaded with a file picker.
*************************************************************/

// can replace this with the SessionManager cookies class when that is finished.
function getLoggedInUser() {
    const storedUser = JSON.parse(localStorage.getItem("user") || "{}");
    return {
        userID: Number(localStorage.getItem("loggedInUserId") || storedUser.userID || localStorage.getItem("userID")),
        given_name: storedUser.given_name || "",
        surname: storedUser.surname || "",
        profile_picture: storedUser.profile_picture || ""
    };
}

// function to make the post time stamps less specific/more vague.
function timeAgo(timestamp) {
    if (!timestamp) return "Just now";

    // mysql returns UTC timestamps as "YYYY-MM-DD HH:MM:SS" -> convert to ISO UTC
    const postDate = new Date(timestamp.replace(" ", "T") + "Z");
    const seconds = Math.floor((Date.now() - postDate.getTime()) / 1000);

    if (isNaN(seconds) || seconds < 60) return "Just now";

    const minutes = Math.floor(seconds / 60);
    if (minutes < 60) return `${minutes}m ago`;

    const hours = Math.floor(minutes / 60);
    if (hours < 24) return `${hours}h ago`;

    const days = Math.floor(hours / 24);
    if (days < 7) return `${days}d ago`;

    // Fall back to a short date (ex: "Nov 15") for posts older than a week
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
            document.getElementById("imageFileName").innerHTML = "";
            return;
        }

        let resultString = "";
        files.forEach((file, i) => {
            resultString = `${resultString}${i > 0 ? ", " : ""}${file.name}`;
            document.getElementById("imageFileName").innerHTML = resultString;
        });
    });
}

function createPostElement(post) {
    const currentUser = getLoggedInUser();
    const article = document.createElement("article");
    article.className = "newsPost border-2 border-[rgb(197,220,221)] shadow-[0_0_15px_rgba(0,0,0,0.1)] rounded-lg p-4 mt-4 w-full h-auto bg-white text-left";
    article.id = `post-${post.postID}`;

    const fullName = `${post.given_name || "User"} ${post.surname || ""}`.trim();
    const firstInitial = (post.given_name || "U").charAt(0);
    const lastInitial = (post.surname || "").charAt(0);
    const initials = `${firstInitial}${lastInitial}`.toUpperCase();

    article.innerHTML = `
        <header class="postHeader flex flex-row items-center justify-between mb-4">
            <div class="flex flex-row items-center gap-4">
                <div class="postAvatar w-[3em] h-[3em] rounded-full  bg-gray-200 flex items-center justify-center font-bold overflow-hidden shrink-0"></div>
                <div>
                    <h4 class="postAuthorName font-bold text-gray-700"></h4>
                    <span class="postTimestamp text-xs text-[rgb(106,125,126)]"></span>
                </div>
            </div>
        </header>

        <div class="postContent my-2">
            <p class="postBody text-left text-gray-700 whitespace-pre-line"></p>
        </div>

        <svg width="0" height="0" class="absolute" aria-hidden="true">
            <defs>
                <symbol id="i-chat" viewBox="0 0 24 24"><path d="M21 15a2 2 0 0 1-2 2H7l-4 4V5a2 2 0 0 1 2-2h14a2 2 0 0 1 2 2z"/></symbol>
            </defs>
        </svg>

        <footer class="postInteractions flex flex-row items-center gap-2 mt-4">
            <button type="button" class="commentButton flex flex-row gap-2 items-center justify-center text-gray-900 align-items bg-linear-to-r from-teal-300 to-[rgb(18,218,218)] rounded-full px-4 cursor-pointer py-1">
                <svg class="size-[1em]" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><use href="#i-chat"/></svg>
                Comment
            </button>
            <button type="button" class="likeButton flex flex-row gap-2 items-center justify-center text-gray-900 align-items bg-linear-to-r from-teal-300 to-[rgb(18,218,218)] rounded-full px-4 cursor-pointer py-1">
                <svg xmlns="http://www.w3.org/2000/svg" class="icon" style="width: 1.5em;height: 1.5em;vertical-align: middle;fill: #000000;overflow: hidden;" version="1.1" viewBox="0 0 1024 1024"><path d="M608 256a53.333333 53.333333 0 0 0-106.666667 0v42.666667a202.666667 202.666667 0 0 1-170.666666 200.106666V725.333333A96 96 0 0 0 426.666667 821.333333h298.666666l2.730667 0.128c7.381333 0.64 16.810667-2.048 26.794667-12.032 10.282667-10.282667 19.541333-27.008 24.661333-48.725333l41.685333-208.64A53.248 53.248 0 0 0 768 501.333333h-128a32 32 0 0 1-32-32V256zM160 810.666667a10.666667 10.666667 0 0 0 10.666667 10.666666h85.333333a10.666667 10.666667 0 0 0 10.666667-10.666666v-309.333334H170.666667a10.666667 10.666667 0 0 0-10.666667 10.666667v298.666667z m512-373.333334H768A117.333333 117.333333 0 0 1 885.333333 554.666667c0 2.133333-0.213333 4.224-0.64 6.314666l-42.666666 213.333334-0.213334 0.981333c-7.168 30.592-21.205333 58.88-41.685333 79.36-20.224 20.224-46.506667 32.341333-75.093333 30.677333H426.666667c-38.698667 0-75.946667-14.08-104.96-39.253333a74.581333 74.581333 0 0 1-65.706667 39.253333H170.666667A74.666667 74.666667 0 0 1 96 810.666667v-298.666667A74.666667 74.666667 0 0 1 170.666667 437.333333h128A138.666667 138.666667 0 0 0 437.333333 298.666667V256a117.333333 117.333333 0 0 1 234.666667 0v181.333333z" fill="#051531" /></svg>
                Like
            </button>
        </footer>
    `;

    const avatarEl = article.querySelector(".postAvatar");
    avatarEl.style.width = "3em";
    avatarEl.style.height = "3em";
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
        const rawSrc = typeof mediaItem === "string" ? mediaItem : (mediaItem.mediaURL || mediaItem.media_url || mediaItem.url || mediaItem.file_path || mediaItem.path);
        if (!rawSrc) {
            return;
        }

        const postImg = document.createElement("img");
        postImg.src = rawSrc.replace(/^\.\//, "/");
        postImg.alt = "Post attachment";
        postImg.className = "mt-3 rounded-lg max-h-96 w-auto max-w-full object-contain";
        postContentEl.appendChild(postImg);
    });    

    if (Number(post.userID) === currentUser.userID) {
        const menuWrapper = document.createElement("div");
        menuWrapper.className = "postMenuWrapper relative";

        menuWrapper.innerHTML = `
            <button type="button" class="postMenuBtn px-2 font-bold cursor-pointer" aria-label="Post options">&#8942;</button>
            <div class="postMenuDropdown hidden absolute left-1/2 -translate-x-1/2 mt-2 bg-white border border-[rgb(197,220,221)] rounded-lg shadow-lg z-10">
                <button type="button" class="deletePostButton px-4 py-2 text-left cursor-pointer text-gray-700">Delete</button>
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
            formData.append("media", postImageInput.files[0]);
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
            createPostModal.close();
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

window.addEventListener("scroll", () => {
    if (window.innerHeight + window.scrollY >= document.body.offsetHeight - 200) {
        loadMorePosts();
    }
});

document.addEventListener("click", () => {
    document.querySelectorAll(".postMenuDropdown").forEach(el => el.classList.add("hidden"));
});