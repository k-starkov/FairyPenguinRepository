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
            
*************************************************************/

// can replace this with the SessionManager cookies class when that is finished.
function getLoggedInUser() {
    const storedUser = JSON.parse(localStorage.getItem("user") || "{}");
    return {
        userID: Number(localStorage.getItem("loggedInUserId") || storedUser.userID || localStorage.getItem("userID")),
        given_name: storedUser.given_name || "",
        surname: storedUser.surname || ""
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


function getLoggedInUser() {
    const storedUser = JSON.parse(localStorage.getItem("user") || "{}");
    return {
        userID: Number(localStorage.getItem("loggedInUserId") || storedUser.userID || localStorage.getItem("userID")),
        given_name: storedUser.given_name || "",
        surname: storedUser.surname || ""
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

function createPostElement(post) {
    const currentUser = getLoggedInUser();
    const article = document.createElement("article");
    article.className = "newsPost border-2 border-gray-600 rounded-lg p-4 mt-6 w-[90%] h-auto bg-white text-left";
    article.id = `post-${post.postID}`;

    const fullName = `${post.given_name || "User"} ${post.surname || ""}`.trim();
    const firstInitial = (post.given_name || "U").charAt(0);
    const lastInitial = (post.surname || "").charAt(0);
    const initials = `${firstInitial}${lastInitial}`.toUpperCase();

    article.innerHTML = `
        <header class="postHeader flex flex-row items-center justify-between mb-4">
            <div class="flex flex-row items-center gap-4">
                <div class="postAvatar w-[3em] h-[3em] rounded-lg border-1 border-gray-600 bg-gray-200 flex items-center justify-center font-bold overflow-hidden shrink-0"></div>
                <div>
                    <h4 class="postAuthorName font-bold"></h4>
                    <span class="postTimestamp text-xs text-gray-500"></span>
                </div>
            </div>
        </header>

        <div class="postContent my-2">
            <p class="postBody text-left"></p>
        </div>

        <footer class="postInteractions flex flex-row items-center gap-2 mt-4">
            <input type="text" placeholder="Write a comment..." class="border-1 border-gray-600 rounded-lg px-2 flex-1">
            <button type="button" class="commentButton border-1 border-gray-600 rounded-lg px-2 bg-gray-300 cursor-pointer">Comment</button>
            <button type="button" class="likeButton border-1 border-gray-600 rounded-lg px-2 bg-gray-300 cursor-pointer">Like</button>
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

    if (Number(post.userID) === currentUser.userID) {
        const menuWrapper = document.createElement("div");
        menuWrapper.className = "postMenuWrapper relative";

        menuWrapper.innerHTML = `
            <button type="button" class="postMenuBtn px-2 font-bold cursor-pointer" aria-label="Post options">&#8942;</button>
            <div class="postMenuDropdown hidden absolute left-1/2 -translate-x-1/2 mt-2 bg-white border-1 border-gray-600 rounded-lg shadow-lg z-10">
                <button type="button" class="deletePostButton px-4 py-2 text-left cursor-pointer">Delete</button>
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
        const response = await fetch(`/posts/feed/${currentUser.userID}?limit=${limit}&offset=${offset}`);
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
        if (!content) {
            return;
        }

        const currentUser = getLoggedInUser();
        createPostButton.disabled = true;

        try {
            const response = await fetch("/posts/create", {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify({
                    userID: currentUser.userID,
                    content: content
                })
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
            method: "DELETE"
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