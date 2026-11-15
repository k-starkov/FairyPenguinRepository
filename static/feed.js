/************************************************************
    ABSTRACT: homePage.js

    DESCRIPTION:

        This JavaScript file applies functionality to the news feed,
        which will be implemented on the homePage.html
        NOTE: Still needs to be implemented.

*************************************************************
    RESPONSIBILITIES:
        getCurrentUserID()      - A temporary function to retrieve the userID until
                                  we get the SessionManager cookies sorted.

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

*************************************************************/

// can replace this with the SessionManager cookies class when that is finished.
function getCurrentUserID() {
    return Number(localStorage.getItem("userID")) || 1;
}

let offset = 0;
const limit = 20;
let isLoading = false;
let hasMorePosts = true;

const feedContainer = document.getElementById("feed-container");
const loadingIndicator = document.getElementById("loading-indicator");

function createPostElement(post) {
    const postDiv = document.createElement("div");
    postDiv.className = "post-card";
    postDiv.id = `post-${post.postID}`;

    const fullName = `${post.given_name || "User"} ${post.surname || ""}`.trim();
    const initials = `${(post.given_name?.[0] || "U")}${(post.surname?.[0] || "")}`.toUpperCase();

    postDiv.innerHTML = `
        <div class="post-header">
            <div class="avatar-circle"></div>
            <div class="post-meta">
                <strong class="post-author"></strong>
                <span class="post-time"></span>
            </div>
        </div>
        <p class="post-body"></p>
    `;

    postDiv.querySelector(".avatar-circle").textContent = initials;
    postDiv.querySelector(".post-author").textContent = fullName;
    postDiv.querySelector(".post-time").textContent = post.created_at;
    postDiv.querySelector(".post-body").textContent = post.content;

    if (post.userID === getCurrentUserID()) {
        const deleteBtn = document.createElement("button");
        deleteBtn.className = "delete-btn";
        deleteBtn.textContent = "Delete";
        deleteBtn.onclick = () => deletePost(post.postID);
        postDiv.querySelector(".post-header").appendChild(deleteBtn);
    }

    return postDiv;
}

// 1. Fetch and render a batch of feed posts (GET /posts/feed/<uint>)
async function loadMorePosts() {
    if (isLoading || !hasMorePosts) return;
    isLoading = true;
    loadingIndicator.style.display = "block";

    try {
        const response = await fetch(`/posts/feed/${currentUserID}?limit=${limit}&offset=${offset}`);
        if (!response.ok) {
            throw new Error(await response.text());
        }

        const posts = await response.json();

        posts.forEach(post => {
            feedContainer.appendChild(createPostElement(post));
        });

        offset += posts.length;

        // If fewer posts came back than we asked for, end of the feed
        if (posts.length < limit) {
            hasMorePosts = false;
        }
    } catch (error) {
        console.error("Failed to load feed:", error);
    } finally {
        isLoading = false;
        loadingIndicator.style.display = "none";
    }
}

// 2. Create a new post (POST /posts/create)
document.getElementById("submit-post-btn").addEventListener("click", async () => {
    const contentInput = document.getElementById("post-content");
    const content = contentInput.value.trim();
    if (!content) return;

    try {
        const response = await fetch("/posts/create", {
            method: "POST",
            headers: { "Content-Type": "application/json" },
            body: JSON.stringify({
                userID: currentUserID,
                content: content
            })
        });

        if (!response.ok) {
            throw new Error(await response.text());
        }

        const newPost = await response.json();

        feedContainer.prepend(createPostElement(newPost));
        offset += 1;
        contentInput.value = "";
    } catch (error) {
        console.error("Failed to create post:", error);
    }
});

// 3. Delete a post (DELETE /posts/delete/<uint>)
async function deletePost(postID) {
    try {
        const response = await fetch(`/posts/delete/${postID}`, {
            method: "DELETE"
        });

        if (!response.ok) {
            throw new Error(await response.text());
        }

        document.getElementById(`post-${postID}`)?.remove();
        offset = Math.max(0, offset - 1);
    } catch (error) {
        console.error("Failed to delete post:", error);
    }
}

// load initial posts when home page opens
loadMorePosts();

// trigger the next set of posts when scrolling near the bottom.
window.addEventListener("scroll", () => {
    if (window.innerHeight + window.scrollY >= document.body.offsetHeight - 200) {
        loadMorePosts();
    }
});