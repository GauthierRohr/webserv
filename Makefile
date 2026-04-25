# General settings
NAME				:=	webserv
TITLE				:=	WEBSERV

## CPP
CXX					:=	c++
CXXFLAGS			:=	-std=c++98 -Wall -Wextra -Werror -MMD -MP -g

## Build paths
BUILD_DIR			:=	build
BINARY				:=	$(NAME)

## Files and folders
SRC_FOLDERS			:=	src \
						src/http_parse \
						src/socket \
						src/cgi_run \
						src/config \
						src/router \
						src/debug_print \
						src/static_file \
						src/response \
						src/server

SRC_src				:=	main.cpp

SRC_src_http_parse	:=	parseHttp.cpp \
						RequestParser.cpp

SRC_src_socket		:=	Socket.cpp
SRC_src_cgi_run		:=	cgi.cpp
SRC_src_config		:=	ConfigParser.cpp \
						HandleConfigErrors.cpp
SRC_src_router		:=	Router.cpp
SRC_src_debug_print	:=	DebugPrint.cpp
SRC_src_static_file	:=	StaticFileHandler.cpp
SRC_src_response	:=	ResponseBuilder.cpp
SRC_src_server		:=	ServerRuntime.cpp \
						ServerStartup.cpp \
						ServerEventLoop.cpp \
						RequestDispatch.cpp


# ---- derived values; no need to touch below ----
SOURCES				:=	$(foreach dir,$(SRC_FOLDERS),$(addprefix $(dir)/,$(SRC_$(subst /,_,$(dir)))))
OBJECTS				:=	$(addprefix $(BUILD_DIR)/,$(SOURCES:.cpp=.o))
INCLUDES			:=	-Isrc/

DEPFILES			:=	$(OBJECTS:.o=.d)

# BINARIES
## Production
all: $(BINARY)

$(BINARY): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $^ -o $@

$(BUILD_DIR)/%.o: %.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

-include $(DEPFILES)

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)

.PHONY: fclean
fclean: clean
	rm -f $(BINARY)
.PHONY: re
re: fclean all

## Debug
.PHONY: debug
debug:
	$(info ===== Source Files =====)
	$(info SRC_FOLDERS       : "$(SRC_FOLDERS)")
	$(info SOURCES           : "$(SOURCES)")
	$(info OBJECTS           : "$(OBJECTS)")
	$(info DEPFILES          : "$(DEPFILES)")
	$(info                   )
	$(info ===== Build Paths =====)
	$(info BUILD_DIR          : "$(BUILD_DIR)")
	$(info                   )
	$(info ===== Compilation Commands =====)
	$(info CXXFLAGS           : "$(CXXFLAGS)")
	$(info Production Binary  : $(CXX) $(CXXFLAGS) $(OBJECTS) -o $(BINARY))
	$(info                   )
	$(info ===== Include Paths =====)
	$(info TEST_INC           : "$(TEST_INC)")
	$(info                   )


.PHONY: vscode_task
vscode_task:
	@echo "==== Production Binary tasks.json snippet ===="
	@echo "\"args\": ["
	@echo "\"-fdiagnostics-color=always\","
	@echo "\"-g\","
	@echo "$(foreach flag,$(CXXFLAGS),\"$(flag)\",)"
	@echo "$(foreach src,$(SOURCES),\"$(src)\",)" | sed 's/,$$//'
	@echo "\"-o\", \"$(BINARY)\""
	@echo "]," 
