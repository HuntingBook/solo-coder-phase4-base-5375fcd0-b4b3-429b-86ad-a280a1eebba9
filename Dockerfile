FROM gcc:14

WORKDIR /app
COPY . .

RUN make all

CMD ["make", "test"]
