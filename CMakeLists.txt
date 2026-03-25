# Define the root of your portfolio for easier referencing
set(PORTFOLIO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Add the raygui/src directory to the include search path
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${PORTFOLIO_ROOT}/raygui/src
    ${PORTFOLIO_ROOT}/raylib/src
)