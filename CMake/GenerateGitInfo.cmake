execute_process(
    COMMAND git branch --show-current
    OUTPUT_VARIABLE GIT_BRANCH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)

execute_process(
    COMMAND git rev-parse HEAD
    OUTPUT_VARIABLE GIT_COMMIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)

string(SUBSTRING "${GIT_COMMIT_HASH}" 0 7 GIT_COMMIT_HASH)

execute_process(
    COMMAND git describe --tags --abbrev=0 --exact-match HEAD
    OUTPUT_VARIABLE GIT_COMMIT_TAG
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)

execute_process(
    COMMAND git remote get-url origin
    OUTPUT_VARIABLE GIT_REMOTE_URL
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)

string(REGEX REPLACE "^[a-z+]+://" "" GIT_REMOTE "${GIT_REMOTE_URL}")
string(REGEX REPLACE "^[^@/]*@" "" GIT_REMOTE "${GIT_REMOTE}")
string(REGEX REPLACE "/+$" "" GIT_REMOTE "${GIT_REMOTE}")
string(REGEX REPLACE "\\.git$" "" GIT_REMOTE "${GIT_REMOTE}")
if(GIT_REMOTE MATCHES "^([^/:]+\\.[^/:]+)(:[0-9]+)?[/:](.+)$")
    set(GIT_HOST "${CMAKE_MATCH_1}")
    set(GIT_PATH "${CMAKE_MATCH_3}")
    string(REGEX MATCH "[^/]+/[^/]+$" GIT_REPO "${GIT_PATH}")
    if(GIT_REPO)
        set(GIT_REPO_URL "https://${GIT_HOST}/${GIT_PATH}")
    endif()
endif()

execute_process(
    COMMAND git --no-optional-locks status --porcelain --untracked-files=no --ignore-submodules=untracked
    OUTPUT_VARIABLE GIT_STATUS
    ERROR_QUIET
)

if(GIT_STATUS STREQUAL "")
    set(GIT_DIRTY 0)
else()
    set(GIT_DIRTY 1)
endif()

configure_file(${INPUT} ${OUTPUT} @ONLY)
