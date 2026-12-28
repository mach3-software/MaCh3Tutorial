#To run use:  docker build -t mach3 .
# KS: Get glorious container from Kamil which will work as a base
ARG BASE_IMAGE=kamilskwarczynski/nukamil:alma9root64004

# Add a label for the author
LABEL maintainer="The MaCh3 Collaboration"
LABEL website="https://mach3-software.github.io/MaCh3/"
LABEL compiler="GNU 11.5.0"
LABEL root_version="v6.40.04"
LABEL python_version="v3.12.16"
LABEL org.opencontainers.image.description="Official MaCh3 Tutorial container"

# Declare the build argument
ARG MACH3_VERSION
ENV MACH3_VERSION=${MACH3_VERSION:-develop}
ENV MACH3_WORK_DIR=/opt/MaCh3Tutorial/
ENV MACH3_INSTALL_DIR=/opt/MaCh3Tutorial/build/

RUN mkdir -p ${MACH3_WORK_DIR}

WORKDIR /opt/
# KS: Let's clone MaCh3Tutorial
RUN --mount=type=ssh git clone https://github.com/mach3-software/MaCh3Tutorial ${MACH3_WORK_DIR}
WORKDIR ${MACH3_WORK_DIR}
RUN git checkout ${MACH3_VERSION}

RUN mkdir -p ${MACH3_INSTALL_DIR}
WORKDIR ${MACH3_INSTALL_DIR}
RUN cmake -DPYTHON_ENABLED=ON ${MACH3_WORK_DIR}
RUN make -j4 && make install

# KS: Need to set them here, otherwise container using this container will not be able to find MaCh3Tutorial
ENV MaCh3Tutorial_ROOT=${MACH3_INSTALL_DIR}
ENV PATH=${MaCh3Tutorial_ROOT}/bin:${PATH} \
    LD_LIBRARY_PATH=${MaCh3Tutorial_ROOT}/lib:${LD_LIBRARY_PATH}

# Start from MaCh3Tutorial install dir
WORKDIR ${MACH3_INSTALL_DIR}
