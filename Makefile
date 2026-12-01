CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -Iinclude
MYSQL_INC ?= C:/Program Files/MySQL/MySQL Server 8.0/include
MYSQL_LIB ?= C:/Program Files/MySQL/MySQL Server 8.0/lib
LDFLAGS  := -static-libgcc -static-libstdc++ -Wl,-Bstatic -lpthread -Wl,-Bdynamic -L"$(MYSQL_LIB)" -lmysql

SRCS := src/main.cpp \
        src/Sha256.cpp \
        src/Utils.cpp \
        src/Person.cpp \
        src/Patient.cpp \
        src/Doctor.cpp \
        src/PatientLinkedList.cpp \
        src/AppointmentQueue.cpp \
        src/ActivityStack.cpp \
        src/DatabaseManager.cpp \
        src/Repositories.cpp \
        src/BackupManager.cpp \
        src/ConsoleUI.cpp \
        src/HospitalApp.cpp

OBJS := $(SRCS:.cpp=.o)
TARGET := HospitalManagementSystem.exe

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -I"$(MYSQL_INC)" -c $< -o $@

test:
	$(CXX) $(CXXFLAGS) tests/dsa_unit_tests.cpp src/Sha256.cpp src/Utils.cpp src/Person.cpp src/Patient.cpp src/Doctor.cpp src/PatientLinkedList.cpp src/AppointmentQueue.cpp src/ActivityStack.cpp -o dsa_unit_tests.exe
	./dsa_unit_tests.exe

clean:
	del /Q src\*.o $(TARGET) dsa_unit_tests.exe 2>NUL || rm -f src/*.o $(TARGET) dsa_unit_tests.exe
